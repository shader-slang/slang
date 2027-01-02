if(SLANG_ENABLE_SLANGRT)
    slang_add_target(
        .
        ${SLANG_LIB_TYPE}
        # This compiles 'core' again with the SLANG_RT_DYNAMIC_EXPORT macro defined
        EXTRA_SOURCE_DIRS ${slang_SOURCE_DIR}/source/core
        USE_EXTRA_WARNINGS
        LINK_WITH_PRIVATE miniz lz4_static Threads::Threads ${CMAKE_DL_LIBS}
        LINK_WITH_PUBLIC unordered_dense::unordered_dense
        EXPORT_MACRO_PREFIX SLANG_RT
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/include
        # The object runtime is shared with the host C++ prelude (slang-host-object-runtime.h).
        INCLUDE_DIRECTORIES_PRIVATE
            ${slang_SOURCE_DIR}/source
            ${slang_SOURCE_DIR}/prelude
        INSTALL
        # This depends on unordered_dense in the header, so we can't export
        # this via cmake without obligating ourselves to also install our
        # bundled version of unordered_dense, give it this different export set
        # name so we don't attempt to export it
        EXPORT_SET_NAME SlangRTTargets
    )
    set_target_properties(
        slang-rt
        PROPERTIES
            VERSION 0.${SLANG_VERSION_NUMERIC}
            SOVERSION 0.${SLANG_VERSION_NUMERIC}
            MACHO_COMPATIBILITY_VERSION 0.0.0
            MACHO_CURRENT_VERSION ${SLANG_VERSION_NUMERIC}
    )
endif()
