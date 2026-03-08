# Build the pybind11 extension module using a plain add_library(MODULE).
#
# Both pybind11_add_module and Python3_add_library are broken on the
# CMake 3.22 + pybind11NewTools combination that ships with Ubuntu 22.04.
# A raw MODULE library bypasses both broken helpers completely; all they
# do under the hood is set the same properties we set explicitly below.

add_library(opus_python MODULE python_bindings.cc)

# pybind11 requires the module to have no "lib" prefix and the correct
# CPython ABI suffix, e.g. opus_python.cpython-310-x86_64-linux-gnu.so
set_target_properties(opus_python PROPERTIES
    PREFIX                   ""
    OUTPUT_NAME              "opus_python"
    SUFFIX                   "${Python3_SOABI_SUFFIX}"
    CXX_VISIBILITY_PRESET    hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# Compute the correct .so suffix if Python3_SOABI_SUFFIX isn't set by the
# FindPython3 version on this host (older CMake may not populate it).
if(NOT Python3_SOABI_SUFFIX)
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" -c
            "import sysconfig; print(sysconfig.get_config_var('EXT_SUFFIX'))"
        OUTPUT_VARIABLE _py_ext_suffix
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    set_target_properties(opus_python PROPERTIES SUFFIX "${_py_ext_suffix}")
endif()

target_include_directories(opus_python PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${OPUS_INCLUDE_DIRS}
    ${pybind11_INCLUDE_DIRS}
    ${Python3_INCLUDE_DIRS}
)

target_link_libraries(opus_python PRIVATE
    gnuradio-opus
    gnuradio::gnuradio-runtime
    ${Python3_LIBRARIES}
)

install(TARGETS opus_python
    DESTINATION ${GR_PYTHON_DIR}/gnuradio/opus
)
