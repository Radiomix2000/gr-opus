"""
gr-opus — GNU Radio Opus audio codec OOT blocks.

Exposes:
    opus_encoder  — float PCM → raw Opus byte frames (no length headers)
    opus_decoder  — raw Opus byte frames → float PCM
"""

from .opus_python import opus_encoder, opus_decoder  # noqa: F401

APPLICATION_VOIP                = 2048
APPLICATION_AUDIO               = 2049
APPLICATION_RESTRICTED_LOWDELAY = 2051

__all__ = [
    "opus_encoder",
    "opus_decoder",
    "APPLICATION_VOIP",
    "APPLICATION_AUDIO",
    "APPLICATION_RESTRICTED_LOWDELAY",
]
