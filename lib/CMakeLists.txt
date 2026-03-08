add_library(gnuradio-opus SHARED
    opus_encoder_impl.cc
    opus_decoder_impl.cc
)

target_include_directories(gnuradio-opus
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${OPUS_INCLUDE_DIRS}
)

target_link_libraries(gnuradio-opus
    PUBLIC
        gnuradio::gnuradio-runtime
    PRIVATE
        ${OPUS_LIBRARIES}
)

# The DEFINE_SYMBOL property automatically adds -Dgnuradio_opus_EXPORTS on
# the build; keep the explicit compile_definitions for clarity.
set_target_properties(gnuradio-opus PROPERTIES
    DEFINE_SYMBOL   "gnuradio_opus_EXPORTS"
    VERSION         "${VERSION}"
    SOVERSION       "${VERSION_MAJOR}"
)

install(TARGETS gnuradio-opus
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
