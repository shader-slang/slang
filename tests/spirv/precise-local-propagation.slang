//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry CSMain -stage compute

// Verify that local `precise` variables propagate `NoContraction` across
// generic inlining, 1-vector legalization, and peephole optimization.

// CHECK-DAG: OpDecorate %[[ADD1:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB1:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB2:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB3:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[SUB4:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[ADD2:[0-9]+]] NoContraction
// CHECK-DAG: OpDecorate %[[MUL1:[0-9]+]] NoContraction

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

struct DF1
{
    float High;
    float Low;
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
    DF1 sumRes = twoSumTest(in0.x, in0.y);
    float p = invMul(float1(in0.z), float1(in0.w)).x;

    // CHECK: %[[ADD1]] = OpFAdd %float
    // CHECK: %[[SUB1]] = OpFSub %float
    // CHECK: %[[SUB2]] = OpFSub %float
    // CHECK: %[[SUB3]] = OpFSub %float
    // CHECK: %[[SUB4]] = OpFSub %float
    // CHECK: %[[ADD2]] = OpFAdd %float
    // CHECK: %[[MUL1]] = OpFMul %float
    OutputData[0] = float4(sumRes.High, sumRes.Low, p, 0.0f);
}