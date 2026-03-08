#pragma once

#include <gnuradio/opus/api.h>
#include <gnuradio/block.h>

namespace gr {
namespace opus {

/*!
 * \brief Opus Audio Decoder Block
 *
 * Decodes raw Opus frames into floating-point audio samples.
 *
 * Input  port 0 : byte  — Raw Opus frames with NO length headers.
 *                         frame_size_ms must match the encoder exactly;
 *                         the block uses it to know how many bytes to
 *                         accumulate before calling opus_decode().
 * Output port 0 : float — PCM samples, normalised to ±1.0.
 *                         Stereo: interleaved L/R pairs.
 *
 * Because Opus is VBR/CBR the encoded frame size in bytes varies, so the
 * decoder buffers incoming bytes until it has accumulated exactly one
 * decoded PCM frame's worth of output, then emits it.  When CBR is used
 * on the encoder side each encoded frame is the same byte length and the
 * stream is trivially synchronised.  With VBR an out-of-band mechanism
 * (e.g. UDP packet boundaries, stream tags, or a thin framing layer) must
 * mark frame boundaries; in that case this block should receive exactly
 * one Opus frame per work() call via tagged_stream or PDU transport.
 *
 * For the common use-case of a direct loopback / wired connection, CBR
 * on the encoder guarantees fixed-size frames and this block works without
 * any additional framing.
 */
class OPUS_API opus_decoder : virtual public gr::block
{
public:
    typedef std::shared_ptr<opus_decoder> sptr;

    /*!
     * \param sample_rate   8000 / 12000 / 16000 / 24000 / 48000 Hz
     *                      Must match the encoder's sample_rate.
     * \param channels      1 (mono) or 2 (stereo)
     *                      Must match the encoder's channels.
     * \param frame_size_ms 2.5 / 5 / 10 / 20 / 40 / 60 ms
     *                      Must match the encoder's frame_size_ms.
     */
    static sptr make(int   sample_rate   = 48000,
                     int   channels      = 1,
                     float frame_size_ms = 20.0f);

    virtual int   get_sample_rate()    const = 0;
    virtual int   get_channels()       const = 0;
    virtual float get_frame_size_ms()  const = 0;
};

} // namespace opus
} // namespace gr
