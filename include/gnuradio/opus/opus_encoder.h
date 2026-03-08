#pragma once

#include <gnuradio/opus/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace opus {

/*!
 * \brief Opus Audio Encoder Block
 *
 * Encodes floating-point audio samples into raw Opus frames.
 *
 * Input  port 0 : float  — PCM samples, normalised to ±1.0.
 *                          Stereo: interleaved L/R pairs.
 * Output port 0 : byte   — Packed raw Opus frames, NO length headers.
 *                          Every frame is exactly the number of bytes
 *                          that opus_encode() returned for that frame.
 *                          Because frame_size_ms is fixed and known to
 *                          both sides, the receiver can resync without
 *                          any framing overhead.
 */
class OPUS_API opus_encoder : virtual public gr::block
{
public:
    typedef std::shared_ptr<opus_encoder> sptr;

    /*!
     * \param sample_rate   8000 / 12000 / 16000 / 24000 / 48000 Hz
     * \param channels      1 (mono) or 2 (stereo)
     * \param frame_size_ms 2.5 / 5 / 10 / 20 / 40 / 60 ms
     * \param bitrate       6000 – 510000 bps
     * \param application   2048 = VOIP  2049 = AUDIO  2051 = RESTRICTED_LOWDELAY
     * \param complexity    0 (fastest) … 10 (best quality)
     * \param vbr           true = VBR, false = CBR
     */
    static sptr make(int   sample_rate    = 48000,
                     int   channels       = 1,
                     float frame_size_ms  = 20.0f,
                     int   bitrate        = 64000,
                     int   application    = 2049,
                     int   complexity     = 10,
                     bool  vbr            = true);

    // Runtime-adjustable parameters
    virtual void set_bitrate(int bitrate)          = 0;
    virtual void set_complexity(int complexity)    = 0;
    virtual void set_vbr(bool vbr)                 = 0;
    virtual void set_frame_size_ms(float ms)       = 0;

    virtual int   get_bitrate()        const = 0;
    virtual int   get_complexity()     const = 0;
    virtual bool  get_vbr()           const = 0;
    virtual float get_frame_size_ms() const = 0;
};

} // namespace opus
} // namespace gr
