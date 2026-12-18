#
# Tools used to generate source during the build:
#

# PCH header for tools that use slang core types
set(SLANG_TOOLS_PCH ${slang_SOURCE_DIR}/source/core/slang-basic.h)

add_custom_target(
    all-generators
    COMMENT "meta target which depends on all generators"
)
set_target_properties(all-generators PROPERTIES FOLDER generators)

if(CMAKE_HOST_WIN32)
    set(CMAKE_HOST_EXECUTABLE_SUFFIX ".exe")
else()
    set(CMAKE_HOST_EXECUTABLE_SUFFIX "")
endif()
function(generator dir)
    if(SLANG_GENERATORS_PATH)
        cmake_parse_arguments(ARG "" "TARGET_NAME" "" ${ARGN})
        if(ARG_TARGET_NAME)
            set(target ${ARG_TARGET_NAME})
        else()
            get_filename_component(target ${dir} NAME)
        endif()
        add_executable(${target} IMPORTED GLOBAL)
        set_property(
            TARGET ${target}
            PROPERTY
                IMPORTED_LOCATION
                    "${SLANG_GENERATORS_PATH}/${target}${CMAKE_HOST_EXECUTABLE_SUFFIX}"
        )
    else()
        # Check if using compiler-core to enable PCH
        string(FIND "${ARGN}" "compiler-core" HAS_COMPILER_CORE)
        if(${HAS_COMPILER_CORE} GREATER -1)
            set(PCH_ARGS PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH})
        else()
            set(PCH_ARGS "")
        endif()
        slang_add_target(
            ${dir}
            EXECUTABLE
            EXCLUDE_FROM_ALL
            USE_FEWER_WARNINGS
            LINK_WITH_PRIVATE core
            OUTPUT_DIR generators
            REQUIRED_BY all-generators
            FOLDER generators
            INSTALL_COMPONENT generators
            EXPORT_SET_NAME SlangGeneratorTargets
            ${PCH_ARGS}
            ${ARGN}
        )
    endif()
endfunction()

if(SLANG_USE_SYSTEM_LUA)
    if(SLANG_OVERRIDE_LUA_PATH)
        message(
            FATAL_ERROR
            "SLANG_USE_SYSTEM_LUA and SLANG_OVERRIDE_LUA_PATH cannot be combined"
        )
    endif()
    find_package(Lua 5.4 QUIET)
    set(slang_fiddle_lua_include_args)
    if(Lua_FOUND)
        set(slang_fiddle_lua_library ${LUA_LIBRARIES})
        # The system include path belongs only to this leaf generator, not its interface.
        set(slang_fiddle_lua_include_args
            INCLUDE_DIRECTORIES_PRIVATE
            ${LUA_INCLUDE_DIR}
        )
    else()
        # FindLua in CMake 3.22 does not search Lua 5.5. Its pkg-config file does.
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SLANG_LUA55 REQUIRED IMPORTED_TARGET lua-5.5)
        set(slang_fiddle_lua_library PkgConfig::SLANG_LUA55)
        # The imported target supplies its own include directories.
    endif()
    # The bundled translation unit compiles Lua's private onelua.c source.
    slang_glob_sources(slang_fiddle_sources slang-fiddle)
    list(
        REMOVE_ITEM
        slang_fiddle_sources
        "${CMAKE_CURRENT_SOURCE_DIR}/slang-fiddle/slang-fiddle-lua.cpp"
    )
    generator(
        slang-fiddle
        EXPLICIT_SOURCE
        ${slang_fiddle_sources}
        LINK_WITH_PRIVATE
        compiler-core
        ${slang_fiddle_lua_library}
        ${slang_fiddle_lua_include_args}
        EXTRA_COMPILE_DEFINITIONS_PRIVATE
        SLANG_USE_SYSTEM_LUA=1
    )
elseif(NOT SLANG_OVERRIDE_LUA_PATH)
    generator(
        slang-fiddle
        LINK_WITH_PRIVATE
        compiler-core
        INCLUDE_DIRECTORIES_PUBLIC
        ${slang_SOURCE_DIR}/external
    )
else()
    generator(
        slang-fiddle
        LINK_WITH_PRIVATE
        compiler-core
        INCLUDE_DIRECTORIES_PUBLIC
        ${SLANG_OVERRIDE_LUA_PATH}
    )
endif()
generator(slang-embed)
generator(slang-generate-monolithic-standard-module-library)
generator(slang-core-module-cache)
generator(slang-generate USE_FEWER_WARNINGS)

generator(slang-lookup-generator LINK_WITH_PRIVATE compiler-core)
generator(slang-capability-generator LINK_WITH_PRIVATE compiler-core)
generator(slang-spirv-embed-generator LINK_WITH_PRIVATE compiler-core)
generator(
    ${slang_SOURCE_DIR}/source/slangc
    TARGET_NAME
    slang-bootstrap
    USE_FEWER_WARNINGS
    EXTRA_COMPILE_DEFINITIONS_PRIVATE
    SLANG_BOOTSTRAP=1
    LINK_WITH_PUBLIC
    slang-without-embedded-core-module
    LINK_WITH_PRIVATE
    prelude
    slang-capability-lookup
    slang-lookup-tables
    Threads::Threads
)

slang_add_target(
    slang-cpp-parser
    STATIC
    EXPORT_MACRO_PREFIX SLANG
    USE_FEWER_WARNINGS
    LINK_WITH_PRIVATE core compiler-core
    INCLUDE_DIRECTORIES_PUBLIC .
    PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
    FOLDER generators
)

#
# Language Server
#
if(SLANG_ENABLE_SLANGD)
    slang_add_target(
        slangd
        EXECUTABLE
        LINK_WITH_PRIVATE
            core
            compiler-core
            slang
            slang-fiddle-output
            slang-capability-defs
            Threads::Threads
        INSTALL
        EXPORT_SET_NAME SlangTargets
    )
endif()

#
# Slang Interpreter
#
if(
    SLANG_ENABLE_SLANG_RHI
    AND (SLANG_ENABLE_TESTS OR SLANG_ENABLE_EXAMPLES OR SLANG_ENABLE_SLANGI)
)
    # `platform` contains the native window abstraction used by both test tools and the HGVM path
    # in `slangi`. Keep it outside the tests-only block so the standalone `slangi` can execute a
    # graph entry point that creates a window.
    slang_add_target(
        platform
        ${SLANG_LIB_TYPE}
        EXCLUDE_FROM_ALL
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE
            core
            imgui
            stb
            $<$<BOOL:${SLANG_ENABLE_XLIB}>:X11::X11>
            slang-rhi
            "$<$<PLATFORM_ID:Darwin>:-framework Cocoa>"
            "$<$<PLATFORM_ID:Darwin>:-framework QuartzCore>"
            ${CMAKE_DL_LIBS}
        LINK_WITH_FRAMEWORK Foundation Cocoa QuartzCore
        EXTRA_COMPILE_DEFINITIONS_PRIVATE
            $<$<BOOL:${SLANG_ENABLE_XLIB}>:SLANG_ENABLE_XLIB=1>
        INCLUDE_FROM_PRIVATE slang-rhi
        INCLUDE_FROM_PUBLIC imgui
        INCLUDE_DIRECTORIES_PUBLIC
            .
            platform
            if
            (not ${SLANG_OVERRIDE_GLM_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC ${SLANG_OVERRIDE_GLM_PATH} endif ()
        EXPORT_MACRO_PREFIX SLANG_PLATFORM
    )
endif()

if(SLANG_ENABLE_SLANGI)
    slang_add_target(
        slangi
        EXECUTABLE
        EXPLICIT_SOURCE
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/main.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgbc-compiler.h
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgvm-native-host.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgvm-native-host.h
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/slangi-options.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/slangi-options.h
        LINK_WITH_PRIVATE core compiler-core slang
        INSTALL
        EXPORT_SET_NAME SlangTargets
    )
    target_link_libraries(slangi PRIVATE slang-hgvm-compiler)
    if(SLANG_ENABLE_SLANG_RHI)
        target_link_libraries(slangi PRIVATE slang-hgvm slang-rhi platform)
        target_compile_definitions(slangi PRIVATE SLANGI_ENABLE_HGVM=1)
        target_sources(slangi PRIVATE slangi/hgvm-trace.cpp slangi/hgvm-trace.h)
        target_sources(
            slangi
            PRIVATE
                slangi/hgvm-event-display.cpp
                slangi/hgvm-event-display.h
                slangi/hgvm-stats.cpp
                slangi/hgvm-stats.h
                slangi/hgvm-stats-console.cpp
                slangi/hgvm-stats-console.h
        )
        target_sources(
            slangi
            PRIVATE slangi/hgvm-debug-cli.cpp slangi/hgvm-debug-cli.h
        )
        target_sources(
            slangi
            PRIVATE slangi/hgvm-debug-dap.cpp slangi/hgvm-debug-dap.h
        )
        # Native slangi distributions need the window library as well as the executable.
        if(SLANG_LIB_TYPE STREQUAL "SHARED")
            install(
                TARGETS platform
                RUNTIME DESTINATION ${runtime_subdir}
                LIBRARY DESTINATION ${library_subdir}
            )
        endif()
    endif()
    if(SLANG_ENABLE_TESTS)
        if(SLANG_ENABLE_SLANG_RHI)
            add_test(
                NAME slangi-engines
                COMMAND
                    ${CMAKE_COMMAND} -DSLANGI=$<TARGET_FILE:slangi>
                    -DTRACKING=${SLANG_ENABLE_HGVM_EVENT_TRACKING}
                    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/slangi/tests/engines.slang
                    -P
                    ${CMAKE_CURRENT_SOURCE_DIR}/slangi/tests/test-engines.cmake
            )
            add_test(
                NAME slangi-trace
                COMMAND
                    ${CMAKE_COMMAND} -DSLANGI=$<TARGET_FILE:slangi>
                    -DSLANGC=$<TARGET_FILE:slangc>
                    -DTRACKING=${SLANG_ENABLE_HGVM_EVENT_TRACKING}
                    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/slangi/tests/graph-trace.slang
                    -DBINARY=${CMAKE_CURRENT_BINARY_DIR}/slangi-trace.hgbc -P
                    ${CMAKE_CURRENT_SOURCE_DIR}/slangi/tests/test-trace.cmake
            )
            add_test(
                NAME slangi-host-graph-disasm
                COMMAND
                    $<TARGET_FILE:slangi> -disasm
                    ${slang_SOURCE_DIR}/tests/compute/hgvm/readback.slang
            )
            set_tests_properties(
                slangi-host-graph-disasm
                PROPERTIES PASS_REGULAR_EXPRESSION "% HGBC Disassembly"
            )
            add_test(
                NAME slangi-hgbc-precompiled-build
                COMMAND
                    $<TARGET_FILE:slangc>
                    ${slang_SOURCE_DIR}/tests/compute/hgvm/readback.slang
                    -target hgbc -o
                    ${CMAKE_CURRENT_BINARY_DIR}/slangi-graph-main.hgbc
            )
            set_tests_properties(
                slangi-hgbc-precompiled-build
                PROPERTIES FIXTURES_SETUP slangi-hgbc-precompiled
            )
            add_test(
                NAME slangi-hgbc-precompiled-main
                COMMAND
                    $<TARGET_FILE:slangi>
                    ${CMAKE_CURRENT_BINARY_DIR}/slangi-graph-main.hgbc
            )
            set_tests_properties(
                slangi-hgbc-precompiled-main
                PROPERTIES FIXTURES_REQUIRED slangi-hgbc-precompiled
            )
            add_test(
                NAME slangi-hgbc-precompiled-disasm
                COMMAND
                    $<TARGET_FILE:slangi> -disasm
                    ${CMAKE_CURRENT_BINARY_DIR}/slangi-graph-main.hgbc
            )
            set_tests_properties(
                slangi-hgbc-precompiled-disasm
                PROPERTIES
                    FIXTURES_REQUIRED slangi-hgbc-precompiled
                    PASS_REGULAR_EXPRESSION "% HGBC Disassembly"
            )
        endif()
    endif()
endif()

if(SLANG_ENABLE_GFX)
    #
    # GFX
    #
    # `gfx` is kept here for legacy reasons. It's not used by any slang tests but some external
    # projects use it. We should remove it in the future.
    slang_add_target(
        gfx
        ${SLANG_LIB_TYPE}
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE
            core
            slang
            Vulkan-Headers
            metal-cpp
            stb
            $<$<BOOL:${SLANG_ENABLE_XLIB}>:X11::X11>
            $<$<BOOL:${SLANG_ENABLE_CUDA}>:CUDA::cuda_driver>
            $<$<BOOL:${SLANG_ENABLE_NVAPI}>:${NVAPI_LIBRARIES}>
        LINK_WITH_FRAMEWORK Foundation Cocoa QuartzCore Metal
        EXTRA_COMPILE_DEFINITIONS_PRIVATE
            $<$<BOOL:${SLANG_ENABLE_CUDA}>:GFX_ENABLE_CUDA>
            $<$<BOOL:${SLANG_ENABLE_OPTIX}>:GFX_OPTIX>
            $<$<BOOL:${SLANG_ENABLE_NVAPI}>:GFX_NVAPI>
            $<$<BOOL:${SLANG_ENABLE_XLIB}>:SLANG_ENABLE_XLIB>
        # This is a shared library, so we need to set a preprocessor macro to mark
        # exported symbols
        EXPORT_MACRO_PREFIX SLANG_GFX
        # slang-gfx is in this directory, anything which depends on gfx should include
        # this
        INCLUDE_DIRECTORIES_PUBLIC
            ${slang_SOURCE_DIR}
            ${slang_SOURCE_DIR}/tools
            ${slang_SOURCE_DIR}/include
            if
            (not ${SLANG_OVERRIDE_SPIRV_TOOLS_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC
            ${SLANG_OVERRIDE_SPIRV_TOOLS_PATH}
            endif
            ()
            if
            (not ${SLANG_OVERRIDE_GLM_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC
            ${SLANG_OVERRIDE_GLM_PATH}
            endif
            ()
            if
            (not ${SLANG_OVERRIDE_IMGUI_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC
            ${SLANG_OVERRIDE_IMGUI_PATH}
            endif
            ()
            if
            (not ${SLANG_OVERRIDE_TINYOBJLOADER_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC ${SLANG_OVERRIDE_TINYOBJLOADER_PATH} endif ()
        INCLUDE_DIRECTORIES_PRIVATE
            ${NVAPI_INCLUDE_DIRS}
            ${CMAKE_CURRENT_BINARY_DIR}/../source/slang/slang-version-header
        INSTALL
        EXPORT_SET_NAME SlangTargets
        FOLDER gfx
    )

    set_target_properties(
        gfx
        PROPERTIES
            VERSION 0.${SLANG_VERSION_NUMERIC}
            SOVERSION 0.${SLANG_VERSION_NUMERIC}
            MACHO_COMPATIBILITY_VERSION 0.0.0
            MACHO_CURRENT_VERSION ${SLANG_VERSION_NUMERIC}
    )

    # Since slang-test does not depend on gfx, we just copy the gfx modules to the slangc
    # directory. So even if slang-test is not built, the gfx modules are still available.
    set(modules_dest_dir $<TARGET_FILE_DIR:slangc>)
    add_custom_target(
        copy-gfx-slang-modules
        COMMAND ${CMAKE_COMMAND} -E make_directory ${modules_dest_dir}
        COMMAND
            ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/gfx/gfx.slang
            ${modules_dest_dir}/gfx.slang
        COMMAND
            ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/gfx/slang.slang
            ${modules_dest_dir}/slang.slang
        WORKING_DIRECTORY ${slang_SOURCE_DIR}
        VERBATIM
    )
    set_target_properties(copy-gfx-slang-modules PROPERTIES FOLDER generators)
    # We install the modules from the source directory rather than from
    # modules_dest_dir, because copy-gfx-slang-modules is built only as a
    # dependency of slang-test. A build without tests (for example, the release
    # package) never runs that copy, so the copied files would not exist.
    install(
        FILES
            ${CMAKE_CURRENT_LIST_DIR}/gfx/gfx.slang
            ${CMAKE_CURRENT_LIST_DIR}/gfx/slang.slang
        DESTINATION ${runtime_subdir}
    )
endif()
if(SLANG_ENABLE_TESTS AND SLANG_ENABLE_SLANG_RHI)
    # ---- spvdb integration for SPVDB_DEBUGGER tests -------------------------
    # spvdb (vendored at tools/spvdb) is a SPIR-V interpreter and source-level
    # debugger. Build libspvdb here and link it into slang-test so that
    # .slang test files under tests/debuginfo can drive the debugger
    # in-process and validate its output with FileCheck.
    #
    # slang-test-main.cpp is the translation unit that compiles the stb_image
    # implementation, so spvdb normally reuses those symbols instead of
    # compiling a second copy. In a static-library build, though, Slang also
    # defines STB_IMAGE_STATIC (see cmake/CompilerFlags.cmake), which makes
    # every stbi_* function internal to slang-test-main.cpp and therefore
    # unreachable from spvdb — there, spvdb has to compile its own copy.
    if(SLANG_LIB_TYPE STREQUAL "STATIC")
        set(SPVDB_PARENT_PROVIDES_STB_IMAGE FALSE)
    else()
        set(SPVDB_PARENT_PROVIDES_STB_IMAGE TRUE)
    endif()
    add_subdirectory(
        "${slang_SOURCE_DIR}/tools/spvdb"
        "${CMAKE_CURRENT_BINARY_DIR}/spvdb"
        EXCLUDE_FROM_ALL
    )

    # spvdb is a vendored library that brings its own warning configuration, so
    # it deliberately does not go through slang_add_target /
    # set_default_compile_options. It is linked into slang-test, though, and
    # sanitizer settings have to match across a whole binary, so apply just the
    # sanitizer flags to it.
    add_sanitizer_options(spvdb)

    # The test executables and runtime-loaded modules
    slang_add_target(
        test-server
        EXECUTABLE
        EXCLUDE_FROM_ALL
        LINK_WITH_PRIVATE core compiler-core slang slang-hgvm slang-hgvm-compiler slang-rhi platform
        INCLUDE_FROM_PRIVATE unit-test slang-rhi
        INCLUDE_DIRECTORIES_PRIVATE
            ${slang_SOURCE_DIR}/tools
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi
        FOLDER test
    )
    target_sources(
        test-server
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgbc-compiler.h
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgvm-native-host.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/hgvm-native-host.h
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/slangi-options.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/slangi/slangi-options.h
    )
    target_sources(
        test-server
        PRIVATE slangi/hgvm-trace.cpp slangi/hgvm-trace.h
    )
    target_sources(
        test-server
        PRIVATE slangi/hgvm-event-display.cpp slangi/hgvm-event-display.h
    )
    slang_add_target(
        test-process
        EXECUTABLE
        EXCLUDE_FROM_ALL
        LINK_WITH_PRIVATE core compiler-core
        FOLDER test
    )

    slang_add_target(
        slang-test
        EXECUTABLE
        USE_FEWER_WARNINGS
        INCLUDE_DIRECTORIES_PUBLIC .
        LINK_WITH_PRIVATE
            core
            compiler-core
            slang
            stb
            spvdb
            ${CMAKE_DL_LIBS}
            Threads::Threads
        INCLUDE_FROM_PRIVATE prelude slang-rhi
        EXTRA_COMPILE_DEFINITIONS_PRIVATE SLANG_ENABLE_SPVDB=1
        PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
        REQUIRES
            # Shared libraries dlopened by slang-test
            slang-reflection-test
            slang-unit-test
            # Used by some tests when they run
            slangd
            test-server
            test-process
        OPTIONAL_REQUIRES
            slangi
            slang-rt
            slang-glslang
            slang-llvm
            copy-dxcompiler
            copy-dxil
            stage-dxc-headers
            copy-webgpu_dawn
            copy-slang-tint
        FOLDER test
        DEBUG_DIR ${slang_SOURCE_DIR}
    )
    add_dependencies(
        slang-test
        slang-collections-module
        slang-neural-module
        slang-portable-raytracing-module
        slang-workgraph-module
    )
    add_dependencies(slang-test slang-numerics-modules)

    set_property(
        DIRECTORY ${slang_SOURCE_DIR}
        PROPERTY VS_STARTUP_PROJECT slang-test
    )

    if(SLANG_ENABLE_GFX)
        add_dependencies(slang-test copy-gfx-slang-modules)
    endif()

    add_test(
        NAME slang-test
        COMMAND
            slang-test -bindir
            ${slang_SOURCE_DIR}/build/$<CONFIG>/${runtime_subdir}
            -expected-failure-list
            ${slang_SOURCE_DIR}/tests/expected-failure.txt
            -expected-failure-list
            ${slang_SOURCE_DIR}/tests/expected-failure-github.txt
        WORKING_DIRECTORY ${slang_SOURCE_DIR}
    )

    slang_add_target(
        unit-test
        OBJECT
        EXCLUDE_FROM_ALL
        INCLUDE_DIRECTORIES_PUBLIC .
        LINK_WITH_PRIVATE core
        INCLUDE_FROM_PRIVATE slang
        INCLUDE_DIRECTORIES_PRIVATE ${slang_SOURCE_DIR}/include
        FOLDER test
    )

    slang_add_target(
        gfx-unit-test
        MODULE
        EXCLUDE_FROM_ALL
        EXTRA_COMPILE_DEFINITIONS_PRIVATE SLANG_SHARED_LIBRARY_TOOL
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE core slang unit-test stb platform slang-rhi slang-hgvm slang-hgvm-compiler
        INCLUDE_FROM_PRIVATE slang-rhi
        PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
        INCLUDE_DIRECTORIES_PUBLIC
            .
            platform
            if
            (not ${SLANG_OVERRIDE_GLM_PATH})
        INCLUDE_DIRECTORIES_PUBLIC ${slang_SOURCE_DIR}/external else ()
        INCLUDE_DIRECTORIES_PUBLIC ${SLANG_OVERRIDE_GLM_PATH} endif ()
        OUTPUT_NAME gfx-unit-test-tool
        REQUIRED_BY slang-test
        FOLDER test/tools
    )
    target_sources(
        gfx-unit-test
        PRIVATE slangi/hgvm-event-display.cpp slangi/hgvm-event-display.h
    )
    target_sources(
        gfx-unit-test
        PRIVATE
            slangi/hgvm-stats.cpp
            slangi/hgvm-stats.h
            slangi/hgvm-stats-console.cpp
            slangi/hgvm-stats-console.h
    )
    # The #11856 unit test drives DeviceCache::acquireDevice, so compile it into this module too.
    target_sources(
        gfx-unit-test
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/render-test/slang-test-device-cache.cpp
    )

    add_subdirectory(render-test)

    slang_add_target(
        slang-unit-test
        MODULE
        EXCLUDE_FROM_ALL
        EXTRA_COMPILE_DEFINITIONS_PRIVATE
            SLANG_SHARED_LIBRARY_TOOL
            SLANG_NO_DEPRECATION
            # The record-replay unit tests call into the record-replay subsystem, which is compiled
            # out when SLANG_ENABLE_RECORD_REPLAY is OFF; the tests guard their bodies on this macro.
            SLANG_ENABLE_RECORD_REPLAY=$<BOOL:${SLANG_ENABLE_RECORD_REPLAY}>
            # The library-unload test needs to know whether slang-glslang links mimalloc (whether
            # slang-compiler does comes from core's SLANG_ENABLE_MIMALLOC).
            $<$<BOOL:${SLANG_GLSLANG_USES_MIMALLOC}>:SLANG_GLSLANG_USES_MIMALLOC=1>
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE
            core
            compiler-core
            unit-test
            slang
            metal-cpp
            Threads::Threads
        LINK_WITH_FRAMEWORK Foundation Metal
        INCLUDE_DIRECTORIES_PRIVATE
            ${slang_SOURCE_DIR}/source
            ${slang_SOURCE_DIR}/examples
        PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
        OUTPUT_NAME slang-unit-test-tool
        FOLDER test/tools
    )
    # slang-repro-validator.cpp is part of the slang DLL's normal source set, but
    # isReproStateValid() is a free function in namespace Slang with no SLANG_API
    # export annotation, so it is not visible from outside the DLL. The unit tests
    # call it directly, so compile the .cpp again into this module without
    # publishing an internal validator as part of the stable public ABI.
    target_sources(
        slang-unit-test
        PRIVATE
            ${slang_SOURCE_DIR}/source/slang/slang-repro-validator.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/options.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/test-context.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/test-keyword-util.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/test-output-path-util.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/test-reporter.cpp
            ${slang_SOURCE_DIR}/tools/slang-test/test-target-util.cpp
    )
    # The unit tests include internal slang headers (e.g. slang-repro.h) that
    # transitively pull in FIDDLE / capability generated headers. The `slang`
    # target consumes these as PRIVATE link dependencies so their include
    # directories do not propagate; expose them here so the unit test compiles.
    target_include_directories(
        slang-unit-test
        PRIVATE
            $<TARGET_PROPERTY:slang-capability-defs,INTERFACE_INCLUDE_DIRECTORIES>
            $<TARGET_PROPERTY:slang-fiddle-output,INTERFACE_INCLUDE_DIRECTORIES>
    )
    if(SLANG_ENABLE_OPTIX)
        target_compile_definitions(
            slang-unit-test
            PRIVATE SLANG_UNIT_TEST_ENABLE_OPTIX=1
        )
        target_include_directories(
            slang-unit-test
            SYSTEM
            PRIVATE ${OptiX_INCLUDE_DIRS}
        )
    endif()
    slang_add_target(
        slang-reflection-test
        MODULE
        EXCLUDE_FROM_ALL
        EXTRA_COMPILE_DEFINITIONS_PRIVATE SLANG_SHARED_LIBRARY_TOOL
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE core slang Threads::Threads
        OUTPUT_NAME slang-reflection-test-tool
        FOLDER test/tools
    )

    slang_add_target(
        slang-profile
        EXECUTABLE
        EXCLUDE_FROM_ALL
        LINK_WITH_PRIVATE core slang
        FOLDER test
    )
endif()

#
# slang-replay tool for replaying the record files
#
if(SLANG_ENABLE_REPLAYER)
    slang_add_target(
        slang-replay
        EXECUTABLE
        # Note: replay-context sources are already compiled into the slang library,
        # so we only add include directories here, not EXTRA_SOURCE_DIRS
        LINK_WITH_PRIVATE core compiler-core slang
        INCLUDE_DIRECTORIES_PUBLIC
            ${slang_SOURCE_DIR}/source/slang-record-replay
        PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
        FOLDER test
    )
endif()

#
# Unit tests that call non-exported `source/slang` entry points directly.
#
# These are separate from `slang-unit-test` because of how they link, not what they
# test. `slang-unit-test` is a shared library loaded by `slang-test`, so it can reach
# only the symbols libslang-compiler exports — and the entry points these tests need
# carry no export annotation, so they are not among them. Linking the compiler
# statically into an executable resolves them at link time instead, with no annotation
# and no change to `source/slang`.
#
# The target is therefore only defined for a static build. Under
# SLANG_LIB_TYPE=SHARED the link would fail by design, so guarding the
# definition here — rather than marking it EXCLUDE_FROM_ALL — means it is part
# of `all` exactly where it can work.
#
# The SLANG_ENABLE_SLANG_RHI condition mirrors the guard on the `unit-test`
# object library this target links against, even though these tests do not use
# the RHI themselves.
if(
    SLANG_ENABLE_TESTS
    AND SLANG_ENABLE_SLANG_RHI
    AND SLANG_LIB_TYPE STREQUAL "STATIC"
)
    slang_add_target(
        slang-static-unit-test
        EXECUTABLE
        USE_FEWER_WARNINGS
        LINK_WITH_PRIVATE core compiler-core unit-test slang Threads::Threads
        INCLUDE_DIRECTORIES_PRIVATE
            ${slang_SOURCE_DIR}/source
            ${slang_SOURCE_DIR}/tools
        PRECOMPILE_HEADERS ${SLANG_TOOLS_PCH}
        FOLDER test
    )
    # The tests include internal slang headers that transitively pull in the
    # FIDDLE and capability generated headers. The `slang` target consumes those
    # as PRIVATE link dependencies so their include directories do not
    # propagate; expose them here, as `slang-unit-test` does.
    target_include_directories(
        slang-static-unit-test
        PRIVATE
            $<TARGET_PROPERTY:slang-capability-defs,INTERFACE_INCLUDE_DIRECTORIES>
            $<TARGET_PROPERTY:slang-fiddle-output,INTERFACE_INCLUDE_DIRECTORIES>
    )
endif()
