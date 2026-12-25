//TEST:SIMPLE(filecheck=CHECK): -target llvm-shader-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=CHECK): -target llvm-shader-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple i686-unknown-linux-gnu

// An `out` or `inout` parameter crosses the native boundary as an address under every calling
// convention. On a target that generates a kernel, the `float3` behind the address is aligned
// to 16 bytes in the memory of the target and to 4 bytes in C, so the generated code passes
// the address of a copy in the layout of the other side and copies the value back. Nothing in
// such a signature depends on the convention of the target, so it also compiles for a target
// whose convention the compiler does not implement, such as 32-bit x86.

__extern_cpp void fill(out float3 v);
// CHECK: declare void @fill(ptr)

// Returns the last element of the vector that `fill` writes. The function reads the vector
// from the copy that it passed, with the alignment that the vector has in C.
export __extern_cpp float callFill()
// CHECK: define float @callFill()
// CHECK: call void @fill(ptr %[[COPY:[0-9]+]])
// CHECK: load <3 x float>, ptr %[[COPY]], align 4
{
    float3 v;
    fill(v);
    return v.z;
}

// Scales `v` by `s`. The function that native code calls reads the vector of the caller with
// the alignment of C, and writes the result back the same way.
export __extern_cpp void scale(inout float3 v, float s)
// CHECK: define void @scale(ptr %v, float %s)
// CHECK: load <3 x float>, ptr %v, align 4
// CHECK: store <3 x float> %{{[0-9]+}}, ptr %v, align 4
{
    v = v * s;
}
