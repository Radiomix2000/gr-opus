#pragma once

#include <gnuradio/opus/opus_encoder.h>
#include <opus/opus.h>
#include <vector>

namespace gr {
namespace opus {

class opus_encoder_impl : public opus_encoder
{
private:
    int   d_sample_rate;
    int   d_channels;
    float d_frame_size_ms;
    int   d_frame_samples;   // samples per channel per frame
    int   d_bitrate;
    int   d_application;
    int   d_complexity;
    bool  d_vbr;

    OpusEncoder* d_encoder;

    void create_encoder();
    void apply_settings();
    static void validate_sample_rate(int sr);
    static void validate_frame_size(float ms);

public:
    opus_encoder_impl(int   sample_rate,
                      int   channels,
                      float frame_size_ms,
                      int   bitrate,
                      int   application,
                      int   complexity,
                      bool  vbr);
    ~opus_encoder_impl() override;

    void forecast(int noutput_items, gr_vector_int& ninput_items_required) override;
    int  general_work(int noutput_items,
                      gr_vector_int& ninput_items,
                      gr_vector_const_void_star& input_items,
                      gr_vector_void_star& output_items) override;

    void set_bitrate(int bitrate)       override;
    void set_complexity(int complexity) override;
    void set_vbr(bool vbr)              override;
    void set_frame_size_ms(float ms)    override;

    int   get_bitrate()        const override;
    int   get_complexity()     const override;
    bool  get_vbr()           const override;
    float get_frame_size_ms() const override;
};

} // namespace opus
} // namespace gr
