// `no-downstream-validation` on the WGSL line: the Tint in `slang-test` converts the module without
// substituting overrides, so it rejects every `override` declaration. The `wgpu` run below compiles
// the same WGSL.
//TEST:SIMPLE(diag=ERROR):-target spirv -entry computeMain -stage compute
//TEST:SIMPLE(diag=ERROR):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute
//TEST:COMPARE_COMPUTE(targets=wgpu, filecheck-buffer=BUF):-output-using-type

// The default value of a specialization constant can depend on another specialization
// constant where the target can express that: a WGSL `override` and a Metal function constant
// take an expression over other constants. SPIR-V stores the default value of `OpSpecConstant`
// as a literal, so for SPIR-V, and for GLSL, whose `constant_id` constants become SPIR-V ones,
// the compiler reports an error rather than emit a wrong literal. HLSL has no specialization
// constants; the constants are members of a constant buffer and the default values go unused.

[SpecializationConstant]
const bool sFlag = true;

[SpecializationConstant]
const bool sOther = false;

[SpecializationConstant]
const int sBase = 7;

[SpecializationConstant]
const bool sAnd = sFlag && true;
//ERROR:   ^^^^ default value of specialization constant is not a compile-time constant
//ERROR:   ^^^^ SPIR-V stores the default value of specialization constant 'sAnd' as a literal

[SpecializationConstant]
const bool sOr = sFlag || sOther;
//ERROR:   ^^^ default value of specialization constant is not a compile-time constant
//ERROR:   ^^^ SPIR-V stores the default value of specialization constant 'sOr' as a literal

[SpecializationConstant]
const int sSelect = sFlag ? 5 : 6;
//ERROR:  ^^^^^^^ default value of specialization constant is not a compile-time constant
//ERROR:  ^^^^^^^ SPIR-V stores the default value of specialization constant 'sSelect' as a literal

[vk::constant_id(10)]
const int sSum = sBase + 1;
//ERROR:  ^^^^ default value of specialization constant is not a compile-time constant
//ERROR:  ^^^^ SPIR-V stores the default value of specialization constant 'sSum' as a literal

// WGSL-DAG: override sAnd_0 : bool = sFlag_0;
// WGSL-DAG: override sOr_0 : bool = sFlag_0 || sOther_0;
// WGSL-DAG: override sSelect_0 : i32 = select(i32(6), i32(5), sFlag_0);
// WGSL-DAG: override sSum_0 : i32 = sBase_0 + i32(1);

// METAL-DAG: constant bool sAnd_0 = is_function_constant_defined(fc_sAnd_0) ? fc_sAnd_0 : sFlag_0;
// METAL-DAG: constant bool sOr_0 = is_function_constant_defined(fc_sOr_0) ? fc_sOr_0 : sFlag_0 || sOther_0;
// METAL-DAG: constant int sSelect_0 = is_function_constant_defined(fc_sSelect_0) ? fc_sSelect_0 : select(int(6), int(5), sFlag_0);
// METAL-DAG: constant int sSum_0 = is_function_constant_defined(fc_sSum_0) ? fc_sSum_0 : sBase_0 + int(1);

// HLSL-DAG: bool sAnd_0;
// HLSL-DAG: bool sOr_0;
// HLSL-DAG: int sSelect_0;
// HLSL-DAG: int sSum_0;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    // BUF: 101
    outputBuffer[0] = sAnd ? 101 : 100;
    // BUF-NEXT: 201
    outputBuffer[1] = sOr ? 201 : 200;
    // BUF-NEXT: 5
    outputBuffer[2] = sSelect;
    // BUF-NEXT: 8
    outputBuffer[3] = sSum;
}
