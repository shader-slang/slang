#
# Our wrapper for Tint, the WGSL compiler of Dawn.
#
# The wrapper is built only when `fetch_dawn_package_for_slang_tint` found a Dawn release
# package for this platform (see cmake/FetchDawnTint.cmake).
#
if(SLANG_TINT_DAWN_PACKAGE_DIR)
    slang_add_target(
        .
        MODULE
        USE_FEWER_WARNINGS
        # The wrapper links the Dawn static libraries, which are not instrumented.
        SKIP_SANITIZERS
        # The version script and the exported symbols list in this directory are not sources.
        EXPLICIT_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/slang-tint.cpp
        LINK_WITH_PRIVATE slang_tint_dawn_library
        INCLUDE_DIRECTORIES_PRIVATE ${slang_SOURCE_DIR}/external
        EXTRA_COMPILE_DEFINITIONS_PRIVATE
            # Dawn compiles Tint with these, and the Tint headers change the layout of some
            # types according to them, so they must match the release package.
            NDEBUG
            DAWN_HAVE_UTILS_BUILD_CONFIG=1
            TINT_BUILD_WGSL_READER=1
            TINT_BUILD_SPV_WRITER=1
        FOLDER generated
    )
    # Dawn exports only what we mark with the export macro of slang-tint.cpp.
    set_target_properties(
        slang-tint
        PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON
    )
    target_include_directories(
        slang-tint
        SYSTEM
        PRIVATE
            ${SLANG_TINT_DAWN_PACKAGE_DIR}/include
            ${SLANG_TINT_DAWN_PACKAGE_DIR}/include/src/tint
            # The Dawn packages do not have src/utils/compiler.h.
            ${slang_SOURCE_DIR}/external/slang-tint-headers/dawn
    )
    if(MSVC)
        # The headers of Tint use __VA_OPT__, which needs the standard-conforming preprocessor.
        target_compile_options(slang-tint PRIVATE /Zc:preprocessor)
        # The Dawn package is compiled with /MD and _ITERATOR_DEBUG_LEVEL=0 in all of its
        # configurations, and the linker rejects objects that use another setting. The
        # library is a separate DLL with its own C runtime, and its interface has only C types,
        # so its runtime can differ from the runtime of the rest of Slang. In a Debug build,
        # Slang defines _DEBUG, and the headers of the C++ library change the setting of
        # _ITERATOR_DEBUG_LEVEL according to it, so we remove it.
        get_target_property(
            slang_tint_definitions
            slang-tint
            COMPILE_DEFINITIONS
        )
        list(REMOVE_ITEM slang_tint_definitions "$<$<CONFIG:Debug>:_DEBUG>")
        set_property(
            TARGET slang-tint
            PROPERTY COMPILE_DEFINITIONS "${slang_tint_definitions}"
        )
        set_target_properties(
            slang-tint
            PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreadedDLL
        )
    endif()

    # Our only interface is the two functions in slang-tint.h. The Dawn libraries define
    # thousands of other symbols, so we bound the export list, as slang-glslang does.
    if(APPLE)
        set(slang_tint_exported_symbols
            "${CMAKE_CURRENT_SOURCE_DIR}/slang-tint.exported-symbols"
        )
        target_link_options(
            slang-tint
            PRIVATE "-Wl,-exported_symbols_list,${slang_tint_exported_symbols}"
        )
        set_property(
            TARGET slang-tint
            APPEND
            PROPERTY LINK_DEPENDS "${slang_tint_exported_symbols}"
        )
    elseif(NOT WIN32)
        set(slang_tint_version_script
            "${CMAKE_CURRENT_SOURCE_DIR}/slang-tint.version-script"
        )
        add_supported_cxx_linker_flags(
            slang-tint
            PRIVATE
            "-Wl,--exclude-libs,ALL"
            "-Wl,--version-script=${slang_tint_version_script}"
        )
        set_property(
            TARGET slang-tint
            APPEND
            PROPERTY LINK_DEPENDS "${slang_tint_version_script}"
        )
    endif()
endif()
