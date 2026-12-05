cmake_minimum_required(VERSION 3.25)
project(compiler-comparison LANGUAGES C CXX)
if(NOT WIN32)
    message(FATAL_ERROR "CUDA/HLSL comparison currently requires Windows")
endif()
set(SLANG_ROOT "" CACHE PATH "Selected Slang package")
set(DXC_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "DXC SDK")
set(CUDA_ROOT "$ENV{CUDA_PATH}" CACHE PATH "CUDA toolkit")
set(SLANG_RHI_SOURCE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/../../external/slang-rhi"
    CACHE PATH
    "Pinned RHI source"
)
set(SLANG_RHI_FETCH_SLANG OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_SLANG_INCLUDE_DIR "${SLANG_ROOT}/include" CACHE STRING "" FORCE)
set(SLANG_RHI_SLANG_BINARY_DIR "${SLANG_ROOT}" CACHE STRING "" FORCE)
set(SLANG_RHI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_BUILD_TESTS_WITH_GLFW OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_ENABLE_OPTIX OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_ENABLE_WGPU OFF CACHE BOOL "" FORCE)
set(SLANG_RHI_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${SLANG_RHI_SOURCE_DIR}" rhi)
add_executable(compare-compile native/compile.cpp)
target_compile_features(compare-compile PRIVATE cxx_std_17)
target_include_directories(
    compare-compile
    PRIVATE
        "${SLANG_ROOT}/include"
        "${DXC_ROOT}/Include/dxc"
        "${CUDA_ROOT}/include"
)
add_executable(compare-runtime native/runtime.cpp)
target_compile_features(compare-runtime PRIVATE cxx_std_17)
target_link_libraries(compare-runtime PRIVATE slang-rhi)
execute_process(
    COMMAND git -C "${SLANG_RHI_SOURCE_DIR}" rev-parse HEAD
    OUTPUT_VARIABLE RHI_REV
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY
)
target_compile_definitions(
    compare-runtime
    PRIVATE COMPARISON_RHI_REV="${RHI_REV}"
)
add_custom_command(
    TARGET compare-runtime
    POST_BUILD
    COMMAND
        ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:slang>
        $<TARGET_FILE_DIR:compare-runtime>
)

add_executable(compare-profile native/compile.cpp)
target_compile_features(compare-profile PRIVATE cxx_std_17)
target_include_directories(
    compare-profile
    PRIVATE
        "${SLANG_ROOT}/include"
        "${DXC_ROOT}/Include/dxc"
        "${CUDA_ROOT}/include"
)
target_compile_definitions(compare-profile PRIVATE COMPARISON_PROFILE=1)
