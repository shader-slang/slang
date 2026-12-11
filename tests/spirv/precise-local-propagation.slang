//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry CSMain -stage compute

// Verify that local `precise` variables, struct fields (both direct assignment and
// aggregate initialization), and swizzled writes propagate `NoContraction` across
// generic inlining, 1-vector legalization, and peephole optimization.

// CHECK-DAG: OpDecorate %[[FIELD_ADD:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[AGG_MUL:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[AGG_ADD:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SWIZ_MUL:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[ADD1:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB1:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB2:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB3:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB4:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[ADD2:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[MUL1:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[GEN_PARAM_MUL:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[GEN_PARAM_ADD:[0-9]+]] NoContraction

vector<float, N> invAdd<let N : int>(vector<float, N> a, vector<float, N> b)
{
    precise vector<float, N> r = a + b;
    return r;
}

vector<float, N> invSub<let N : int>(vector<float, N> a, vector<float, N> b)
{
    precise vector<float, N> r = a - b;
    return r;
}

vector<float, N> invMul<let N : int>(vector<float, N> a, vector<float, N> b)
{
    precise vector<float, N> r = a * b;
    return r;
}

T consumePreciseGeneric<T : __BuiltinFloatingPointType>(T val)
{
    precise T r = val;
    return r;
}

struct DF1
{
    float High;
    float Low;
};

struct PreciseFieldStruct
{
    precise float x;
    float y;
};

DF1 twoSumTest(float a, float b)
{
    float s = invAdd(float1(a), float1(b)).x;
    float v = invSub(float1(s), float1(a)).x;
    float q = invSub(float1(s), float1(v)).x;
    float r = invSub(float1(a), float1(q)).x;
    float t = invSub(float1(b), float1(v)).x;
    DF1 res;
    res.High = s;
    res.Low  = invAdd(float1(r), float1(t)).x;
    return res;
}

StructuredBuffer<float4> InputData;
RWStructuredBuffer<float4> OutputData;

[numthreads(1, 1, 1)]
void CSMain(uint3 tid : SV_DispatchThreadID)
{
    float4 in0 = InputData[0];

    // 1. Struct field declared `precise` via explicit member assignment
    // CHECK: %[[FIELD_ADD]] = OpFAdd %float
    PreciseFieldStruct s;
    s.x = in0.y + in0.z;
    s.y = in0.w;

    // 2. Struct field declared `precise` via aggregate initialization (a * b + c)
    // CHECK: %[[AGG_MUL]] = OpFMul %float
    // CHECK: %[[AGG_ADD]] = OpFAdd %float
    PreciseFieldStruct sAgg = { in0.x * in0.z + in0.w, in0.y / in0.w };

    // 3. Swizzled write to a `precise` vector
    // CHECK: %[[SWIZ_MUL]] = OpFMul %v2float
    precise float4 swizVec = float4(0.0f);
    swizVec.xy = in0.xy * in0.zw;

    // 4. Generic helper functions + 1-vector legalization + twoSum
    // CHECK: %[[ADD1]] = OpFAdd %float
    // CHECK: %[[SUB1]] = OpFSub %float
    // CHECK: %[[SUB2]] = OpFSub %float
    // CHECK: %[[SUB3]] = OpFSub %float
    // CHECK: %[[SUB4]] = OpFSub %float
    // CHECK: %[[ADD2]] = OpFAdd %float
    DF1 sumRes = twoSumTest(in0.x, in0.y);

    // CHECK: %[[MUL1]] = OpFMul %float
    float p = invMul(float1(in0.z), float1(in0.w)).x;

    // 5. Generic function propagating `precise` from parameter to specialized call-site argument
    // CHECK: %[[GEN_PARAM_MUL]] = OpFMul %float
    // CHECK: %[[GEN_PARAM_ADD]] = OpFAdd %float
    float genArgRes = consumePreciseGeneric(in0.x * in0.w + in0.y);

    OutputData[0] = float4(sumRes.High, sumRes.Low, p, 0.0f);
    OutputData[1] = float4(s.x, s.y, swizVec.x, swizVec.y);
    OutputData[2] = float4(sAgg.x, sAgg.y, genArgRes, 0.0f);
}