cmake_minimum_required(VERSION 3.25)
project(runtime_compile_compare LANGUAGES CXX)
if(NOT WIN32)
    message(
        FATAL_ERROR
        "The matched compiler harness currently requires Windows"
    )
endif()
set(SLANG_ROOT "" CACHE PATH "Slang release package")
set(DXC_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "DXC SDK with Include/dxc")
set(CUDA_ROOT "$ENV{CUDA_PATH}" CACHE PATH "CUDA toolkit")
add_executable(compile-compare ../native/compile-compare.cpp)
target_compile_features(compile-compare PRIVATE cxx_std_17)
target_include_directories(
    compile-compare
    PRIVATE
        "${SLANG_ROOT}/include"
        "${DXC_ROOT}/Include/dxc"
        "${CUDA_ROOT}/include"
)
