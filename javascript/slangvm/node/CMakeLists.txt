# Node-API needs only headers and, on Windows, the public list of symbols.
# Use a local npm installation or a package supplied by the build host.
find_path(
    SLANG_NODE_API_HEADERS
    NAMES include/node_api.h
    HINTS
        "${slang_SOURCE_DIR}/javascript/slangvm/node_modules/node-api-headers"
        "${slang_SOURCE_DIR}/node_modules/node-api-headers"
    DOC "Root of the node-api-headers npm package"
)
if(SLANG_NODE_API_HEADERS)
    set(node_api_include "${SLANG_NODE_API_HEADERS}/include")
elseif(NOT WIN32)
    # Some systems ship the same headers in a Node development package.
    find_path(node_api_include node_api.h PATH_SUFFIXES node REQUIRED)
endif()
if(NOT EXISTS "${node_api_include}/node_api.h")
    message(
        FATAL_ERROR
        "Set SLANG_NODE_API_HEADERS to the root directory of the node-api-headers npm package."
    )
endif()

slang_add_target(
    .
    MODULE
    TARGET_NAME slangvm-node
    OUTPUT_NAME slangvm
    EXPLICIT_SOURCE slangvm-node.cpp
    LINK_WITH_PRIVATE core slang-hgvm slang-hgvm-compiler
    INCLUDE_DIRECTORIES_PRIVATE
        "${node_api_include}"
        "${slang_BINARY_DIR}/source/standard-modules/slang-standard-module-config-header"
    EXTRA_COMPILE_DEFINITIONS_PRIVATE BUILDING_NODE_EXTENSION
)
# Reuse the CLI's per-interpreter interval collector, without its terminal UI.
target_sources(
    slangvm-node
    PRIVATE "${slang_SOURCE_DIR}/tools/slangi/hgvm-stats.cpp"
)
target_include_directories(
    slangvm-node
    PRIVATE "${slang_SOURCE_DIR}/tools/slangi"
)
set_target_properties(slangvm-node PROPERTIES PREFIX "" SUFFIX ".node")
add_dependencies(slangvm-node slang-host-modules)
add_custom_command(
    TARGET slangvm-node
    POST_BUILD
    COMMAND
        "${CMAKE_COMMAND}" "-DSOURCE_DIR=${slang_SOURCE_DIR}"
        "-DVERSION=${SLANG_VERSION_FULL}"
        "-DOUTPUT=$<TARGET_FILE:slangvm-node>.json" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/write-build-info.cmake"
    VERBATIM
)

# The embedding process provides Node-API. Delay loading lets the addon use
# a different executable even though the import library names node.exe.
if(WIN32)
    if(NOT MSVC)
        message(
            FATAL_ERROR
            "The Windows Node-API addon requires an MSVC-compatible toolchain."
        )
    endif()
    set(node_api_def "${SLANG_NODE_API_HEADERS}/def/node_api.def")
    if(NOT EXISTS "${node_api_def}")
        message(FATAL_ERROR "Missing Node-API export list: ${node_api_def}")
    endif()
    set(import_dir "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
    set(node_api_lib "${import_dir}/node-api.lib")
    add_custom_command(
        OUTPUT "${node_api_lib}"
        BYPRODUCTS "${import_dir}/node-api.exp"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${import_dir}"
        COMMAND
            "${CMAKE_AR}" /nologo
            "/machine:${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}"
            "/def:${node_api_def}" "/out:${node_api_lib}"
        DEPENDS "${node_api_def}"
        VERBATIM
    )
    add_custom_target(slangvm-node-imports DEPENDS "${node_api_lib}")
    add_dependencies(slangvm-node slangvm-node-imports)
    target_link_libraries(slangvm-node PRIVATE "${node_api_lib}" delayimp)
    target_link_options(slangvm-node PRIVATE /DELAYLOAD:node.exe)
    # The Vulkan SDK enables sharing rendered GPU textures with D3D11.
    # Without the SDK, applications can still request a CPU snapshot.
    if(SLANG_RHI_ENABLE_VULKAN)
        find_package(Vulkan QUIET)
        if(Vulkan_FOUND)
            target_sources(slangvm-node PRIVATE slangvm-node-textures.cpp)
            target_compile_definitions(
                slangvm-node
                PRIVATE SLANG_NODE_SHARED_TEXTURES=1
            )
            target_link_libraries(
                slangvm-node
                PRIVATE Vulkan::Vulkan d3d11 dxgi
            )
            # Keep other backends usable on hosts without a Vulkan runtime.
            target_link_options(slangvm-node PRIVATE /DELAYLOAD:vulkan-1.dll)
        endif()
    endif()
elseif(APPLE)
    target_link_options(slangvm-node PRIVATE "LINKER:-undefined,dynamic_lookup")
else()
    # Allow the loader to resolve Node-API symbols for this module only.
    get_target_property(link_options slangvm-node LINK_OPTIONS)
    if(link_options)
        list(REMOVE_ITEM link_options "-Wl,--no-undefined")
        set_property(
            TARGET slangvm-node
            PROPERTY LINK_OPTIONS "${link_options}"
        )
    endif()
endif()

if(SLANG_ENABLE_TESTS)
    find_program(SLANG_NODE_EXECUTABLE node)
    if(SLANG_NODE_EXECUTABLE)
        foreach(suite fields scopes types)
            add_test(
                NAME slangvm-node-${suite}
                COMMAND
                    "${SLANG_NODE_EXECUTABLE}" --expose-gc
                    "${slang_SOURCE_DIR}/javascript/slangvm/tests/node/${suite}.cjs"
                    $<TARGET_FILE:slangvm-node>
                WORKING_DIRECTORY "${slang_SOURCE_DIR}"
            )
        endforeach()
    endif()
endif()
