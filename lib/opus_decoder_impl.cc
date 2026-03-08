#include "opus_decoder_impl.h"
#include <gnuradio/io_signature.h>
#include <stdexcept>
#include <cstring>
#include <algorithm>

namespace gr {
namespace opus {

// ── Factory ───────────────────────────────────────────────────────────────────

opus_decoder::sptr opus_decoder::make(int sample_rate, int channels,
                                       float frame_size_ms)
{
    return gnuradio::make_block_sptr<opus_decoder_impl>(
        sample_rate, channels, frame_size_ms);
}

// ── Helpers ───────────────────────────────────────────────────────────────────

void opus_decoder_impl::validate_sample_rate(int sr)
{
    if (sr != 8000 && sr != 12000 && sr != 16000 && sr != 24000 && sr != 48000)
        throw std::invalid_argument("sample_rate must be 8000, 12000, 16000, 24000, or 48000");
}

void opus_decoder_impl::validate_frame_size(float ms)
{
    if (ms != 2.5f && ms != 5.0f && ms != 10.0f &&
        ms != 20.0f && ms != 40.0f && ms != 60.0f)
        throw std::invalid_argument("frame_size_ms must be 2.5, 5, 10, 20, 40, or 60");
}

int opus_decoder_impl::ms_to_samples(float ms, int sample_rate)
{
    return static_cast<int>(ms * sample_rate / 1000.0f);
}

// ── Constructor ───────────────────────────────────────────────────────────────

opus_decoder_impl::opus_decoder_impl(int sample_rate, int channels,
                                     float frame_size_ms)
    : gr::block("opus_decoder",
                gr::io_signature::make(1, 1, sizeof(uint8_t)),
                gr::io_signature::make(1, 1, sizeof(float)))
    , d_sample_rate(sample_rate)
    , d_channels(channels)
    , d_frame_size_ms(frame_size_ms)
    , d_frame_samples(0)
    , d_decoder(nullptr)
    , d_frame_bytes(0)
{
    validate_sample_rate(sample_rate);
    if (channels != 1 && channels != 2)
        throw std::invalid_argument("channels must be 1 or 2");
    validate_frame_size(frame_size_ms);

    d_frame_samples = ms_to_samples(frame_size_ms, sample_rate);

    int err;
    d_decoder = opus_decoder_create(sample_rate, channels, &err);
    if (err != OPUS_OK || !d_decoder)
        throw std::runtime_error(std::string("opus_decoder_create failed: ") +
                                 opus_strerror(err));

    set_fixed_rate(false);

    // Output multiple = one full decoded frame at a time keeps the
    // scheduler from under-allocating the output buffer.
    set_output_multiple(d_frame_samples * d_channels);
}

opus_decoder_impl::~opus_decoder_impl()
{
    if (d_decoder) {
        opus_decoder_destroy(d_decoder);
        d_decoder = nullptr;
    }
}

// ── Scheduling ────────────────────────────────────────────────────────────────

void opus_decoder_impl::forecast(int noutput_items,
                                  gr_vector_int& ninput_items_required)
{
    // If we already know the CBR frame byte count, ask for exactly that.
    // Otherwise ask for 1 byte so we start accumulating.
    // The output multiple ensures noutput_items >= frame_samples*channels.
    if (d_frame_bytes > 0) {
        int frames = noutput_items / (d_frame_samples * d_channels);
        if (frames < 1) frames = 1;
        ninput_items_required[0] =
            frames * d_frame_bytes - static_cast<int>(d_buf.size());
        if (ninput_items_required[0] < 1)
            ninput_items_required[0] = 1;
    } else {
        ninput_items_required[0] = 1;
    }
}

// ── Work ──────────────────────────────────────────────────────────────────────

int opus_decoder_impl::general_work(int noutput_items,
                                     gr_vector_int& ninput_items,
                                     gr_vector_const_void_star& input_items,
                                     gr_vector_void_star& output_items)
{
    const uint8_t* in  = static_cast<const uint8_t*>(input_items[0]);
    float*         out = static_cast<float*>(output_items[0]);

    const int pcm_per_frame = d_frame_samples * d_channels;
    const int avail_in      = ninput_items[0];
    const int avail_out     = noutput_items; // in floats

    if (avail_out < pcm_per_frame)
        return 0;

    // ── Case 1: CBR frame size known ─────────────────────────────────────────
    // We know exactly how many bytes form one frame.  Drain bytes from the
    // internal buffer first, then from the new input, decoding whole frames.
    if (d_frame_bytes > 0) {
        // Append new input to buffer
        d_buf.insert(d_buf.end(), in, in + avail_in);

        int consumed_from_input = avail_in;
        int produced = 0;
        int buf_offset = 0;

        while ((int)d_buf.size() - buf_offset >= d_frame_bytes &&
               produced + pcm_per_frame <= avail_out)
        {
            std::vector<opus_int16> pcm16(pcm_per_frame);
            int samples = opus_decode(d_decoder,
                                      d_buf.data() + buf_offset,
                                      d_frame_bytes,
                                      pcm16.data(),
                                      d_frame_samples,
                                      0);
            if (samples < 0) {
                GR_LOG_ERROR(d_logger,
                    std::string("opus_decode error: ") + opus_strerror(samples));
                // Skip this frame's bytes and try to recover
                buf_offset += d_frame_bytes;
                continue;
            }

            const int total = samples * d_channels;
            for (int i = 0; i < total; ++i)
                out[produced + i] = static_cast<float>(pcm16[i]) / 32768.0f;

            produced   += total;
            buf_offset += d_frame_bytes;
        }

        // Remove consumed bytes from buffer
        if (buf_offset > 0)
            d_buf.erase(d_buf.begin(), d_buf.begin() + buf_offset);

        consume_each(consumed_from_input);
        return produced;
    }

    // ── Case 2: CBR frame size not yet known — probe with increasing byte count
    // We try decoding with every byte we have until we get a successful decode,
    // then lock in d_frame_bytes for all future calls.
    // This probe only runs once at stream start.
    d_buf.insert(d_buf.end(), in, in + avail_in);
    consume_each(avail_in);

    if ((int)d_buf.size() < 1)
        return 0;

    // Try decoding the whole buffer as a single frame
    std::vector<opus_int16> pcm16(pcm_per_frame);
    int samples = opus_decode(d_decoder,
                              d_buf.data(),
                              static_cast<opus_int32>(d_buf.size()),
                              pcm16.data(),
                              d_frame_samples,
                              0);
    if (samples < 0) {
        // Not enough data yet — wait for more
        return 0;
    }

    // Lock in CBR frame size
    d_frame_bytes = static_cast<int>(d_buf.size());
    GR_LOG_INFO(d_logger,
        "Opus decoder: detected frame size = " + std::to_string(d_frame_bytes) + " bytes");

    const int total = samples * d_channels;
    if (avail_out < total)
        return 0;

    for (int i = 0; i < total; ++i)
        out[i] = static_cast<float>(pcm16[i]) / 32768.0f;

    d_buf.clear();
    return total;
}

} // namespace opus
} // namespace gr
