// Regression test: GLSL sign(genType) must return genType (float / vecN / double),
// not int. The old behaviour used the HLSL sign() overloads which return int, so
//
//   sign(x) / 2        (with x = -3.0)
//
// performed integer division and produced 0 instead of the correct -0.5.
//
// GLSL spec (§8.3): sign(genType x) → genType, sign(genIType x) → genIType.
// In SPIR-V this means FSign (not SSign) with a float result type, with no
// surrounding ConvertFToS / ConvertSToF round-trip.

// --- Codegen checks (no GPU required) ---

//TEST:SIMPLE_EX(filecheck=SPIR): -lang glsl tests/glsl-intrinsic/glsl-sign-float-type.slang -stage compute -entry computeMain -target spirv -emit-spirv-directly
//TEST:SIMPLE_EX(filecheck=SPIR_NO_INT_CAST): -lang glsl tests/glsl-intrinsic/glsl-sign-float-type.slang -stage compute -entry computeMain -target spirv -emit-spirv-directly
//TEST:SIMPLE_EX(filecheck=GLSL): -lang glsl tests/glsl-intrinsic/glsl-sign-float-type.slang -stage compute -entry computeMain -target glsl
//TEST:SIMPLE_EX(filecheck=WGSL): -lang glsl tests/glsl-intrinsic/glsl-sign-float-type.slang -stage compute -entry computeMain -target wgsl
//TEST:SIMPLE_EX(filecheck=WGSL_NO_INT_CAST): -lang glsl tests/glsl-intrinsic/glsl-sign-float-type.slang -stage compute -entry computeMain -target wgsl

// --- Runtime check ---

// Vulkan checks slots 0..4 only (BUF): SPIR-V FSign leaves the NaN result
// unspecified. CPU and CUDA use the generic fallback in glsl.meta.slang and
// also check the edge inputs in slots 5..14 (FALLBACK). The output is printed
// as hex bit patterns on every row, so -0.0 and NaN are checked exactly.
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=BUF):-entry computeMain -source-language glsl -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=FALLBACK):-entry computeMain -source-language glsl
//TEST:COMPARE_COMPUTE(targets=cuda, filecheck-buffer=FALLBACK):-entry computeMain -source-language glsl

#version 450
layout(local_size_x = 1) in;

// Input: -3.0, 3.0, -1.0, then the edge inputs -0.0, +0.0, +inf, -inf, NaN,
// all as float bit patterns.
//TEST_INPUT:ubuffer(data=[0xC0400000 0x40400000 0xBF800000 0x80000000 0x00000000 0x7F800000 0xFF800000 0x7FC00000], stride=4):name=inputBuffer
layout(binding = 0) buffer InputBlock { float data[]; } inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
layout(binding = 1) buffer OutputBlock { float data[]; } outputBuffer;

void computeMain()
{
    float nx = inputBuffer.data[0]; // -3.0
    float px = inputBuffer.data[1]; //  3.0
    float nz = inputBuffer.data[2]; // -1.0

    // --- scalar float ---
    // sign(float) must produce a float result via FSign; there must be no
    // OpConvertFToS (cast to int) wrapping the result, and division must use
    // FDiv not SDiv.
    //
    // SPIR: FSign
    // SPIR-NOT: OpConvertFToS
    outputBuffer.data[0] = sign(nx) / 2.0;    // expected: -0.5
    outputBuffer.data[1] = sign(px) / 2.0;    // expected:  0.5

    // --- vec2 float ---
    // The vector overload must also stay in float: FSign %v2float, not
    // FSign %v2float + ConvertFToS %v2int.
    //
    // SPIR: FSign
    // SPIR-NOT: OpConvertFToS
    vec2 v = vec2(nx, px);
    vec2 sv = sign(v) / 2.0;
    outputBuffer.data[2] = sv.x;              // expected: -0.5
    outputBuffer.data[3] = sv.y;              // expected:  0.5

    // --- scalar float, division by integer literal ---
    // The original bug report used `sign(x) / 2` (integer literal). After the
    // fix, the integer literal must be promoted to float so the division
    // remains a float operation.
    //
    // SPIR: FSign
    // SPIR-NOT: OpSDiv
    outputBuffer.data[4] = sign(nx) / 2;   // expected: -0.5 (nx = -3.0)

    // GLSL output must not emit the int(sign(...)) wrapper that the old
    // code produced for float sign().
    // GLSL-NOT: int(sign(
    // GLSL: sign(

    // WGSL output must emit native sign()
    // WGSL: sign(

    // BUF: BF000000
    // BUF-NEXT: 3F000000
    // BUF-NEXT: BF000000
    // BUF-NEXT: 3F000000
    // BUF-NEXT: BF000000

    // FALLBACK: BF000000
    // FALLBACK-NEXT: 3F000000
    // FALLBACK-NEXT: BF000000
    // FALLBACK-NEXT: 3F000000
    // FALLBACK-NEXT: BF000000

    // --- edge inputs: -0.0, +0.0, +inf, -inf, NaN ---
    float e[5];
    for (int i = 0; i < 5; i++)
        e[i] = inputBuffer.data[3 + i];

    // Scalar float.
    for (int i = 0; i < 5; i++)
        outputBuffer.data[5 + i] = sign(e[i]);
    // FALLBACK-NEXT: 80000000
    // FALLBACK-NEXT: {{^0$}}
    // FALLBACK-NEXT: 3F800000
    // FALLBACK-NEXT: BF800000
    // FALLBACK-NEXT: 7FC00000

    // vec4, then a NaN lane in a vec2.
    vec4 ev = sign(vec4(e[0], e[1], e[2], e[3]));
    outputBuffer.data[10] = ev.x;
    outputBuffer.data[11] = ev.y;
    outputBuffer.data[12] = ev.z;
    outputBuffer.data[13] = ev.w;
    outputBuffer.data[14] = sign(vec2(e[4], e[4])).x;
    // FALLBACK-NEXT: 80000000
    // FALLBACK-NEXT: {{^0$}}
    // FALLBACK-NEXT: 3F800000
    // FALLBACK-NEXT: BF800000
    // FALLBACK-NEXT: 7FC00000
}

// Global absence check: after the fix no float→int conversion should appear
// anywhere in the SPIR-V produced for a pure-float sign() shader.
// SPIR_NO_INT_CAST-NOT: OpConvertFToS
// SPIR_NO_INT_CAST-NOT: OpSDiv

// Global absence check (WGSL): ensure no integer wrapper surrounds sign() calls anywhere in WGSL output.
// WGSL_NO_INT_CAST-NOT: i32(sign(
// WGSL_NO_INT_CAST-NOT: vec2<i32>(sign(
