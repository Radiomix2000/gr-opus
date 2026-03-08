#include "opus_encoder_impl.h"
#include <gnuradio/io_signature.h>
#include <stdexcept>
#include <cstring>
#include <algorithm>

namespace gr {
namespace opus {

static int ms_to_samples(float ms, int sample_rate)
{
    return static_cast<int>(ms * sample_rate / 1000.0f);
}

// ── Factory ───────────────────────────────────────────────────────────────────

opus_encoder::sptr opus_encoder::make(int sample_rate, int channels,
                                       float frame_size_ms, int bitrate,
                                       int application, int complexity, bool vbr)
{
    return gnuradio::make_block_sptr<opus_encoder_impl>(
        sample_rate, channels, frame_size_ms, bitrate, application, complexity, vbr);
}

// ── Constructor ───────────────────────────────────────────────────────────────

opus_encoder_impl::opus_encoder_impl(int sample_rate, int channels,
                                     float frame_size_ms, int bitrate,
                                     int application, int complexity, bool vbr)
    : gr::block("opus_encoder",
                gr::io_signature::make(1, 1, sizeof(float)),
                gr::io_signature::make(1, 1, sizeof(uint8_t)))
    , d_sample_rate(sample_rate)
    , d_channels(channels)
    , d_frame_size_ms(frame_size_ms)
    , d_frame_samples(0)
    , d_bitrate(bitrate)
    , d_application(application)
    , d_complexity(complexity)
    , d_vbr(vbr)
    , d_encoder(nullptr)
{
    validate_sample_rate(sample_rate);
    if (channels != 1 && channels != 2)
        throw std::invalid_argument("channels must be 1 or 2");
    validate_frame_size(frame_size_ms);
    if (bitrate < 6000 || bitrate > 510000)
        throw std::invalid_argument("bitrate must be between 6000 and 510000 bps");

    d_frame_samples = ms_to_samples(frame_size_ms, sample_rate);

    set_fixed_rate(false);
    create_encoder();
}

opus_encoder_impl::~opus_encoder_impl()
{
    if (d_encoder) {
        opus_encoder_destroy(d_encoder);
        d_encoder = nullptr;
    }
}

// ── Internal helpers ──────────────────────────────────────────────────────────

void opus_encoder_impl::create_encoder()
{
    if (d_encoder) {
        opus_encoder_destroy(d_encoder);
        d_encoder = nullptr;
    }
    int err;
    d_encoder = opus_encoder_create(d_sample_rate, d_channels, d_application, &err);
    if (err != OPUS_OK || !d_encoder)
        throw std::runtime_error(std::string("opus_encoder_create failed: ") +
                                 opus_strerror(err));
    apply_settings();
}

void opus_encoder_impl::apply_settings()
{
    opus_encoder_ctl(d_encoder, OPUS_SET_BITRATE(d_bitrate));
    opus_encoder_ctl(d_encoder, OPUS_SET_COMPLEXITY(d_complexity));
    opus_encoder_ctl(d_encoder, OPUS_SET_VBR(d_vbr ? 1 : 0));
}

void opus_encoder_impl::validate_sample_rate(int sr)
{
    if (sr != 8000 && sr != 12000 && sr != 16000 && sr != 24000 && sr != 48000)
        throw std::invalid_argument("sample_rate must be 8000, 12000, 16000, 24000, or 48000");
}

void opus_encoder_impl::validate_frame_size(float ms)
{
    if (ms != 2.5f && ms != 5.0f && ms != 10.0f &&
        ms != 20.0f && ms != 40.0f && ms != 60.0f)
        throw std::invalid_argument("frame_size_ms must be 2.5, 5, 10, 20, 40, or 60");
}

// ── Setters ───────────────────────────────────────────────────────────────────

void opus_encoder_impl::set_bitrate(int bitrate)
{
    if (bitrate < 6000 || bitrate > 510000)
        throw std::invalid_argument("bitrate out of range");
    d_bitrate = bitrate;
    opus_encoder_ctl(d_encoder, OPUS_SET_BITRATE(d_bitrate));
}

void opus_encoder_impl::set_complexity(int complexity)
{
    if (complexity < 0 || complexity > 10)
        throw std::invalid_argument("complexity must be 0-10");
    d_complexity = complexity;
    opus_encoder_ctl(d_encoder, OPUS_SET_COMPLEXITY(d_complexity));
}

void opus_encoder_impl::set_vbr(bool vbr)
{
    d_vbr = vbr;
    opus_encoder_ctl(d_encoder, OPUS_SET_VBR(d_vbr ? 1 : 0));
}

void opus_encoder_impl::set_frame_size_ms(float ms)
{
    validate_frame_size(ms);
    d_frame_size_ms  = ms;
    d_frame_samples  = ms_to_samples(ms, d_sample_rate);
    create_encoder(); // reset encoder state for new frame size
}

// ── Getters ───────────────────────────────────────────────────────────────────

int   opus_encoder_impl::get_bitrate()        const { return d_bitrate; }
int   opus_encoder_impl::get_complexity()     const { return d_complexity; }
bool  opus_encoder_impl::get_vbr()           const { return d_vbr; }
float opus_encoder_impl::get_frame_size_ms() const { return d_frame_size_ms; }

// ── Scheduling ────────────────────────────────────────────────────────────────

void opus_encoder_impl::forecast(int noutput_items,
                                  gr_vector_int& ninput_items_required)
{
    // We need exactly one frame's worth of PCM input per encoded frame out.
    // Each encoded frame is at most 1275 bytes (Opus spec limit).
    const int max_bytes_per_frame = 1275;
    int frames = (noutput_items + max_bytes_per_frame - 1) / max_bytes_per_frame;
    if (frames < 1) frames = 1;
    ninput_items_required[0] = frames * d_frame_samples * d_channels;
}

int opus_encoder_impl::general_work(int noutput_items,
                                     gr_vector_int& ninput_items,
                                     gr_vector_const_void_star& input_items,
                                     gr_vector_void_star& output_items)
{
    const float* in  = static_cast<const float*>(input_items[0]);
    uint8_t*     out = static_cast<uint8_t*>(output_items[0]);

    const int samples_per_frame  = d_frame_samples * d_channels;
    const int max_bytes_per_frame = 1275; // Opus hard limit per RFC 6716

    int available_input = ninput_items[0];
    if (available_input < samples_per_frame)
        return 0;

    int frames_in  = available_input / samples_per_frame;
    int frames_out = noutput_items  / max_bytes_per_frame;
    int frames     = std::min(frames_in, std::max(1, frames_out));

    int consumed = 0;
    int produced = 0;

    for (int f = 0; f < frames; ++f) {
        // Check output space for a worst-case frame
        if (produced + max_bytes_per_frame > noutput_items)
            break;

        // Float → int16
        const float* pcm = in + f * samples_per_frame;
        std::vector<opus_int16> pcm16(samples_per_frame);
        for (int i = 0; i < samples_per_frame; ++i) {
            float s = pcm[i];
            s = s >  1.0f ?  1.0f : (s < -1.0f ? -1.0f : s);
            pcm16[i] = static_cast<opus_int16>(s * 32767.0f);
        }

        // Encode directly into output buffer — no intermediate copy, no header
        int encoded_bytes = opus_encode(d_encoder,
                                        pcm16.data(),
                                        d_frame_samples,
                                        out + produced,
                                        max_bytes_per_frame);
        if (encoded_bytes < 0) {
            GR_LOG_ERROR(d_logger,
                std::string("opus_encode error: ") + opus_strerror(encoded_bytes));
            break;
        }

        produced += encoded_bytes;
        consumed += samples_per_frame;
    }

    consume_each(consumed);
    return produced;
}

} // namespace opus
} // namespace gr
