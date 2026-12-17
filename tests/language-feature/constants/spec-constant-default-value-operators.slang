// `no-downstream-validation` on the WGSL line: the Tint in `slang-test` converts the module without
// substituting overrides, so it rejects every `override` declaration. The `wgpu` run below compiles
// the same WGSL.
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
//TEST:COMPARE_COMPUTE(targets=vk+glsl+wgpu, filecheck-buffer=BUF):-output-using-type

// The default value of a specialization constant is a value at the scope of the module, so
// `&&`, `||` and `?:` in it are operations on all of their operands, and they fold when the
// operands are constants.

static const bool kOn = true;
static const bool kOff = false;

[SpecializationConstant]
const bool sAnd = kOn && kOff;

[SpecializationConstant]
const bool sOr = kOff || kOn;

[SpecializationConstant]
const bool sNested = (kOn && !kOff) || kOff;

[SpecializationConstant]
const int sSelect = kOn && kOff ? 5 : 6;

[vk::constant_id(10)]
const int sChain = (kOff || kOn) ? (kOff ? 1 : 2) : 3;

// SPIRV-DAG: %sAnd = OpSpecConstantFalse %bool
// SPIRV-DAG: %sOr = OpSpecConstantTrue %bool
// SPIRV-DAG: %sNested = OpSpecConstantTrue %bool
// SPIRV-DAG: %sSelect = OpSpecConstant %int 6
// SPIRV-DAG: %sChain = OpSpecConstant %int 2

// WGSL-DAG: override sAnd_0 : bool = false;
// WGSL-DAG: override sOr_0 : bool = true;
// WGSL-DAG: override sNested_0 : bool = true;
// WGSL-DAG: override sSelect_0 : i32 = i32(6);
// WGSL-DAG: override sChain_0 : i32 = i32(2);

// METAL-DAG: constant bool sAnd_0 = is_function_constant_defined(fc_sAnd_0) ? fc_sAnd_0 : false;
// METAL-DAG: constant bool sOr_0 = is_function_constant_defined(fc_sOr_0) ? fc_sOr_0 : true;
// METAL-DAG: constant bool sNested_0 = is_function_constant_defined(fc_sNested_0) ? fc_sNested_0 : true;
// METAL-DAG: constant int sSelect_0 = is_function_constant_defined(fc_sSelect_0) ? fc_sSelect_0 : int(6);
// METAL-DAG: constant int sChain_0 = is_function_constant_defined(fc_sChain_0) ? fc_sChain_0 : int(2);

//TEST_INPUT:ubuffer(data=[0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    // BUF: 100
    outputBuffer[0] = sAnd ? 101 : 100;
    // BUF-NEXT: 201
    outputBuffer[1] = sOr ? 201 : 200;
    // BUF-NEXT: 301
    outputBuffer[2] = sNested ? 301 : 300;
    // BUF-NEXT: 6
    outputBuffer[3] = sSelect;
    // BUF-NEXT: 2
    outputBuffer[4] = sChain;
}
