// A `double` matrix determinant is computed with element-type arithmetic on every
// target rather than a native intrinsic: the native intrinsics are not uniformly
// double-capable — on HLSL, DXC's `determinant` overloads are `float`-only and would
// silently narrow a `double` matrix to `float`.

// ---- Run 1: HLSL emission — the double matrix expands, the native call is absent.
// ---- The emitted HLSL is validated with DXC where available (the harness drops
// ---- the flag on machines without it), since DXC's float-only overloads are the
// ---- downstream whose silent narrowing this fix removes.
//TEST:SIMPLE(filecheck=CHECK_DOUBLE):-target hlsl -profile cs_6_0 -entry computeDouble -line-directive-mode none -validate-with-downstream-compiler
// The arithmetic pattern pins that a cofactor line from the specialized
// `determinant_0` body survives; paired with the -NOT probes below it means
// "expansion present, native call absent, expansion still inlined".
// CHECK_DOUBLE: outputs_0
// CHECK_DOUBLE-NOT: determinant(
// CHECK_DOUBLE-NOT: __determinantExpansion
// CHECK_DOUBLE: {{.*\*.*-.*}}
// CHECK_DOUBLE: computeDouble
// CHECK_DOUBLE-NOT: determinant(
// CHECK_DOUBLE-NOT: __determinantExpansion

// ---- Run 2: HLSL emission — the float matrix keeps the native intrinsic ----
//TEST:SIMPLE(filecheck=CHECK_FLOAT):-target hlsl -profile cs_6_0 -entry computeFloat -line-directive-mode none
// CHECK_FLOAT: determinant(float3x3

// ---- Run 3: GLSL emission — the double matrix expands there too, not the native `determinant(dmat)` ----
//TEST:SIMPLE(filecheck=CHECK_GLSL):-target glsl -profile glsl_450 -entry computeDouble -line-directive-mode none
// The arithmetic pattern pins a cofactor line from the specialized `determinant_0` body.
// CHECK_GLSL: dmat3x3
// CHECK_GLSL-NOT: determinant(
// CHECK_GLSL: {{.*\*.*-.*}}
// CHECK_GLSL-NOT: determinant(
// CHECK_GLSL-NOT: __determinantExpansion

// ---- Run 4: HLSL emission — the 1x1 double determinant expands too. A 1x1 matrix
// ---- is rejected by every codegen target except the D3D family (HLSL/DXIL) — the
// ---- 1x1 validation gate exempts `isD3DTarget` targets — so the N=1 arm gets
// ---- emission coverage here rather than a CPU runtime check.
//TEST:SIMPLE(filecheck=CHECK_D1):-target hlsl -profile cs_6_0 -entry computeDouble1 -line-directive-mode none
// CHECK_D1: matrix<double,1L,1L>
// CHECK_D1-NOT: determinant(
// CHECK_D1: return m_0
// CHECK_D1-NOT: determinant(

// ---- Run 5: SPIR-V emission — the native glsl450 Determinant opcode is absent; the
// ---- OpEntryPoint anchor fails the run if compilation breaks.
//TEST:SIMPLE(filecheck=CHECK_SPV):-target spirv-asm -entry computeDouble -line-directive-mode none
// CHECK_SPV: OpEntryPoint
// CHECK_SPV-NOT: Determinant

// ---- Run 6: CPU — the expansion matches independent oracles in full double precision ----
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK_CPU):-output-using-type

// The input comes from a buffer so that no constant folding is involved. Words 0..1
// carry `1 + 2^-30` as an IEEE-754 pair; the remaining words are the pi-digit
// entries of the dense 4x4 integer matrix below.
//TEST_INPUT:ubuffer(data=[0x400000 0x3ff00000 0 0x40080000 0 0x3ff00000 0 0x40100000 0 0x3ff00000 0 0x40140000 0 0x40220000 0 0x40000000 0 0x40180000 0 0x40140000 0 0x40080000 0 0x40140000 0 0x40200000 0 0x40220000 0 0x401C0000 0 0x40220000 0 0x40080000], stride=4):name=inBuf
//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer

RWStructuredBuffer<double> inBuf;
RWStructuredBuffer<double> outputs;
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeDouble()
{
    double x = inBuf[0];
    double3x3 m = double3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    outputs[0] = determinant(m);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeFloat()
{
    float x = 1.0f;
    float3x3 m = float3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    outputs[0] = double(determinant(m));
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeDouble1()
{
    matrix<double, 1, 1> m = matrix<double, 1, 1>(inBuf[0]);
    outputs[0] = determinant(m);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    double x = inBuf[0];

    // N=2: dense entries 3, 1, 4, 1 from the buffer; 3*1 - 1*4 == -1.
    double2x2 m2 = double2x2(inBuf[1], inBuf[2], inBuf[3], inBuf[4]);
    outputBuffer[0] = int(determinant(m2) == -1.0);

    // N=3: the motivating case — a diagonal matrix with `1 + 2^-30` on the diagonal
    // has that exact value as its determinant, so the comparison only succeeds if
    // the whole expansion runs in double precision: a detour through `float` rounds
    // the result to `1.0`.
    double3x3 m3 = double3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    outputBuffer[1] = int(determinant(m3) == x);

    // N=4: a dense integer matrix whose determinant is exactly 98, so a transposed
    // index in the expansion miscompiles loudly. The integer arithmetic is exact
    // in `double`, making the comparison bit-for-bit rather than tolerance-based.
    double4x4 m4 = double4x4(
        inBuf[1], inBuf[2], inBuf[3], inBuf[4],
        inBuf[5], inBuf[6], inBuf[7], inBuf[8],
        inBuf[9], inBuf[10], inBuf[11], inBuf[12],
        inBuf[13], inBuf[14], inBuf[15], inBuf[16]);
    outputBuffer[2] = int(determinant(m4) == 98.0);
}

// CHECK_CPU: type: int32_t
// CHECK_CPU-NEXT: 1
// CHECK_CPU-NEXT: 1
// CHECK_CPU-NEXT: 1
