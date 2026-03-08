cmake_minimum_required(VERSION 3.16)
project(gr-opus CXX C)

# Policies
cmake_policy(SET CMP0011 NEW)
cmake_policy(SET CMP0068 NEW)  # RPATH on macOS

# C++ standard — GNURadio 3.10 requires C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Version ──────────────────────────────────────────────────────────────────
set(VERSION_MAJOR 1)
set(VERSION_MINOR 0)
set(VERSION_PATCH 0)
set(VERSION "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_PATCH}")

# ── Standard install dirs (GNUInstallDirs gives us CMAKE_INSTALL_LIBDIR etc.) ─
include(GNUInstallDirs)

# ── GNU Radio 3.10 ───────────────────────────────────────────────────────────
# GR 3.10 ships its own CMake modules; find_package populates:
#   GNURADIO_RUNTIME_INCLUDE_DIRS, gnuradio::gnuradio-runtime, etc.
#   It also sets GR_PYTHON_DIR (the site-packages path to install into).
find_package(Gnuradio "3.10" REQUIRED COMPONENTS runtime)

# GR's CMake helpers — GrPython gives us GR_PYTHON_DIR
list(APPEND CMAKE_MODULE_PATH ${GNURADIO_CMAKE_MODULE_PATH})
include(GrPython)

# ── Boost ─────────────────────────────────────────────────────────────────────
find_package(Boost REQUIRED)

# ── Opus ──────────────────────────────────────────────────────────────────────
find_package(PkgConfig REQUIRED)
pkg_check_modules(OPUS REQUIRED opus)

# ── Python + pybind11 ────────────────────────────────────────────────────────
# GrPython / GNURadio 3.10 uses pybind11 exclusively — no SWIG needed.
find_package(Python3 REQUIRED COMPONENTS Interpreter Development)
find_package(pybind11 REQUIRED)

# ── Install paths ─────────────────────────────────────────────────────────────
# GR_PYTHON_DIR is set by GrPython to the correct site-packages location.
# GRC blocks live under the gnuradio data dir.
set(GR_INCLUDE_DIR  ${CMAKE_INSTALL_INCLUDEDIR}/gnuradio/opus)
set(GRC_BLOCKS_DIR  ${CMAKE_INSTALL_DATADIR}/gnuradio/grc/blocks)

# ── Subdirectories ────────────────────────────────────────────────────────────
add_subdirectory(include)
add_subdirectory(lib)
add_subdirectory(python)
add_subdirectory(grc)
