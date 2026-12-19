//TEST:SIMPLE(filecheck=HOST): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0
//TEST:SIMPLE(filecheck=KERNEL): -target llvm-shader-ir -emit-cpu-via-llvm -whole-program -O0

// Checks the layout of the memory that the code of an LLVM target reaches through a pointer.
// A target that generates host code shares that memory with C and C++ code, so the memory has
// the C layout, where a `float3` is three floats with the alignment of a float. A target that
// generates a kernel keeps the LLVM layout, which aligns a `float3` to 16 bytes as LLVM aligns
// its vector types.

// The `float` follows the `float3`, so its offset tells the two layouts apart: 12 bytes in the
// C layout, and 16 bytes in the LLVM layout.
struct Light
{
    float3 direction;
    float intensity;
}

export __extern_cpp float readIntensity(Light* light)
// HOST: define float @readIntensity(ptr %light)
// HOST: getelementptr i8, ptr %light, i32 12
// KERNEL: define float @readIntensity(ptr %light)
// KERNEL: getelementptr i8, ptr %light, i32 16
{
    return light.intensity;
}
