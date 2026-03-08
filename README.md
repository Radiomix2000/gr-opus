# gr-opus — GNU Radio 3.10 OOT Module

Out-of-tree (OOT) GNU Radio blocks for encoding and decoding audio with the **Opus** codec.  
Raw Opus frames are produced/consumed — no OGG or other container wrappers.

> **GNURadio 3.9+ note:** SWIG has been completely removed. This module uses
> **pybind11** exclusively, matching GNURadio 3.10's own binding strategy.

## Blocks

### Opus Encoder (`opus_encoder`)

| Port | Direction | Type  | Description |
|------|-----------|-------|-------------|
| `audio in` | Input | `float` | PCM samples, normalised to ±1.0. Stereo = interleaved L/R. |
| `opus frames` | Output | `byte` | Framed byte stream: `[uint32_t len][opus_bytes…]` per frame. |

**Parameters:**

| Parameter | Values | Default | Runtime-changeable |
|-----------|--------|---------|-------------------|
| `sample_rate` | 8000 / 12000 / 16000 / 24000 / 48000 | 48000 | No |
| `channels` | 1 / 2 | 1 | No |
| `frame_size_ms` | 2.5 / 5 / 10 / 20 / 40 / 60 | 20.0 | Yes (re-creates encoder) |
| `bitrate` | 6000 – 510000 bps | 64000 | Yes |
| `application` | 2048 / 2049 / 2051 | 2049 | No |
| `complexity` | 0 – 10 | 10 | Yes |
| `vbr` | True / False | True | Yes |

Application constants:

| Value | Constant | Use |
|-------|----------|-----|
| 2048 | `OPUS_APPLICATION_VOIP` | Optimised for speech / VoIP |
| 2049 | `OPUS_APPLICATION_AUDIO` | General music / high quality |
| 2051 | `OPUS_APPLICATION_RESTRICTED_LOWDELAY` | Minimum latency |

### Opus Decoder (`opus_decoder`)

| Port | Direction | Type  | Description |
|------|-----------|-------|-------------|
| `opus frames` | Input | `byte` | Framed byte stream (same format as encoder output) |
| `audio out` | Output | `float` | Decoded PCM samples, normalised to ±1.0 |

**Parameters:**

| Parameter | Values | Default |
|-----------|--------|---------|
| `sample_rate` | 8000 / 12000 / 16000 / 24000 / 48000 | 48000 |
| `channels` | 1 / 2 | 1 |

## Frame Wire Format

Each encoded frame in the byte stream is prefixed by a 4-byte little-endian
`uint32_t` carrying the number of Opus-payload bytes that follow:

```
 0               1               2               3
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|           Frame Length (uint32_t, little-endian)              |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                    Raw Opus Frame Payload …                    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

Frames are concatenated without any gaps. The decoder reads the 4-byte header,
consumes exactly that many payload bytes, then expects the next header.

## Project Layout

```
gr-opus/
├── CMakeLists.txt                     ← Top-level (GNURadio 3.10, pybind11, no SWIG)
├── README.md
├── include/gnuradio/opus/
│   ├── api.h                          ← DLL-export macro
│   ├── opus_encoder.h                 ← Public encoder interface
│   └── opus_decoder.h                 ← Public decoder interface
├── lib/
│   ├── opus_encoder_impl.h / .cc      ← Encoder implementation
│   └── opus_decoder_impl.h  / .cc     ← Decoder implementation
├── python/
│   ├── CMakeLists.txt
│   ├── bindings/
│   │   ├── CMakeLists.txt             ← pybind11_add_module(opus_python …)
│   │   └── python_bindings.cc         ← pybind11 bindings (encoder + decoder)
│   └── gnuradio/opus/
│       └── __init__.py                ← Python package entry point
└── grc/
    ├── opus_encoder.block.yml         ← GRC block descriptor
    └── opus_decoder.block.yml
```

## Dependencies

| Dependency | Version | Package (Debian/Ubuntu) |
|------------|---------|-------------------------|
| GNU Radio | ≥ 3.10 | `gnuradio` |
| libopus | ≥ 1.1 | `libopus-dev` |
| pybind11 | ≥ 2.6 | `python3-pybind11` or via pip |
| CMake | ≥ 3.16 | `cmake` |
| pkg-config | any | `pkg-config` |

> **No SWIG required.** GNURadio 3.9 removed SWIG; do not install it for this module.

## Build & Install

```bash
# 1. Install build dependencies
sudo apt-get install libopus-dev python3-pybind11 cmake pkg-config

# 2. Configure
cmake -S gr-opus -B gr-opus/build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr

# 3. Build
cmake --build gr-opus/build -j$(nproc)

# 4. Install (needs sudo if prefix is /usr)
sudo cmake --install gr-opus/build
```

After installation, restart GNU Radio Companion. The blocks appear under the **[Opus]** category.

## Usage Example (Python Flowgraph)

```python
from gnuradio import gr, audio, blocks
from gnuradio.opus import opus_encoder, opus_decoder, APPLICATION_VOIP

class top_block(gr.top_block):
    def __init__(self):
        super().__init__()

        src = audio.source(48000, "", True)          # microphone
        enc = opus_encoder(
            sample_rate   = 48000,
            channels      = 1,
            frame_size_ms = 20.0,
            bitrate       = 32000,
            application   = APPLICATION_VOIP,
            complexity    = 10,
            vbr           = True,
        )
        dec = opus_decoder(sample_rate=48000, channels=1)
        snk = audio.sink(48000, "", True)            # speakers

        self.connect(src, enc, dec, snk)
```

## Notes

- **Stereo:** The `audio.source` block outputs separate per-channel streams. Use
  an `interleave` block before the encoder and a `deinterleave` block after the
  decoder to match the expected interleaved L/R float format.
- **Internal resampling:** Opus always processes audio at 48 kHz internally. When
  `sample_rate` is set to a lower value, libopus resamples transparently — no
  extra GNURadio blocks required.
- **Latency:** Minimum algorithmic latency = `frame_size_ms` + Opus look-ahead
  (~6.5 ms for AUDIO, ~2.5 ms for RESTRICTED_LOWDELAY).

