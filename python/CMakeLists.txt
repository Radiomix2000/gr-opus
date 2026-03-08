# ── Python package files ──────────────────────────────────────────────────────
# GR_PYTHON_DIR is set by GrPython to the correct site-packages sub-path,
# e.g. lib/python3.11/dist-packages or lib/python3.11/site-packages.
GR_PYTHON_INSTALL(
    FILES
        gnuradio/opus/__init__.py
    DESTINATION ${GR_PYTHON_DIR}/gnuradio/opus
)

# ── pybind11 extension module ─────────────────────────────────────────────────
add_subdirectory(bindings)
