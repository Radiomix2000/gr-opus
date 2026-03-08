/*
 * gr-opus pybind11 bindings — GNU Radio 3.10
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <gnuradio/opus/opus_encoder.h>
#include <gnuradio/opus/opus_decoder.h>

namespace py = pybind11;

PYBIND11_MODULE(opus_python, m)
{
    m.doc() = "GNU Radio Opus audio codec OOT blocks";

    m.attr("APPLICATION_VOIP")                = 2048;
    m.attr("APPLICATION_AUDIO")               = 2049;
    m.attr("APPLICATION_RESTRICTED_LOWDELAY") = 2051;

    py::module_::import("gnuradio.gr");

    // ── opus_encoder ──────────────────────────────────────────────────────────
    py::class_<gr::opus::opus_encoder,
               gr::block,
               std::shared_ptr<gr::opus::opus_encoder>>(m, "opus_encoder")
        .def(py::init([](int sample_rate, int channels, float frame_size_ms,
                         int bitrate, int application, int complexity, bool vbr)
             {
                 return gr::opus::opus_encoder::make(
                     sample_rate, channels, frame_size_ms,
                     bitrate, application, complexity, vbr);
             }),
             py::arg("sample_rate")   = 48000,
             py::arg("channels")      = 1,
             py::arg("frame_size_ms") = 20.0f,
             py::arg("bitrate")       = 64000,
             py::arg("application")   = 2049,
             py::arg("complexity")    = 10,
             py::arg("vbr")           = true)
        .def("set_bitrate",       &gr::opus::opus_encoder::set_bitrate,       py::arg("bitrate"))
        .def("set_complexity",    &gr::opus::opus_encoder::set_complexity,     py::arg("complexity"))
        .def("set_vbr",           &gr::opus::opus_encoder::set_vbr,           py::arg("vbr"))
        .def("set_frame_size_ms", &gr::opus::opus_encoder::set_frame_size_ms, py::arg("ms"))
        .def("get_bitrate",       &gr::opus::opus_encoder::get_bitrate)
        .def("get_complexity",    &gr::opus::opus_encoder::get_complexity)
        .def("get_vbr",           &gr::opus::opus_encoder::get_vbr)
        .def("get_frame_size_ms", &gr::opus::opus_encoder::get_frame_size_ms);

    // ── opus_decoder ──────────────────────────────────────────────────────────
    py::class_<gr::opus::opus_decoder,
               gr::block,
               std::shared_ptr<gr::opus::opus_decoder>>(m, "opus_decoder")
        .def(py::init([](int sample_rate, int channels, float frame_size_ms)
             {
                 return gr::opus::opus_decoder::make(sample_rate, channels, frame_size_ms);
             }),
             py::arg("sample_rate")   = 48000,
             py::arg("channels")      = 1,
             py::arg("frame_size_ms") = 20.0f)
        .def("get_sample_rate",    &gr::opus::opus_decoder::get_sample_rate)
        .def("get_channels",       &gr::opus::opus_decoder::get_channels)
        .def("get_frame_size_ms",  &gr::opus::opus_decoder::get_frame_size_ms);
}
