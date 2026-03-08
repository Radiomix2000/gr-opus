#pragma once

#include <gnuradio/opus/opus_decoder.h>
#include <opus/opus.h>
#include <vector>

namespace gr {
namespace opus {

class opus_decoder_impl : public opus_decoder
{
private:
    int   d_sample_rate;
    int   d_channels;
    float d_frame_size_ms;
    int   d_frame_samples;      // PCM samples per channel per frame

    OpusDecoder* d_decoder;

    // Byte buffer — accumulates incoming bytes until we have a full CBR frame.
    // With CBR each encoded frame is the same byte count, computed after the
    // first decode call and stored in d_frame_bytes.
    std::vector<uint8_t> d_buf;
    int d_frame_bytes;           // 0 = not yet known (determined after 1st decode)

    // Absolute maximum PCM samples per frame across all valid configurations:
    // 48 kHz × 60 ms × 2 ch = 5760
    static constexpr int MAX_FRAME_SAMPLES = 5760;

    static void validate_sample_rate(int sr);
    static void validate_frame_size(float ms);
    static int  ms_to_samples(float ms, int sample_rate);

public:
    opus_decoder_impl(int sample_rate, int channels, float frame_size_ms);
    ~opus_decoder_impl() override;

    void forecast(int noutput_items, gr_vector_int& ninput_items_required) override;
    int  general_work(int noutput_items,
                      gr_vector_int& ninput_items,
                      gr_vector_const_void_star& input_items,
                      gr_vector_void_star& output_items) override;

    int   get_sample_rate()    const override { return d_sample_rate; }
    int   get_channels()       const override { return d_channels; }
    float get_frame_size_ms()  const override { return d_frame_size_ms; }
};

} // namespace opus
} // namespace gr
