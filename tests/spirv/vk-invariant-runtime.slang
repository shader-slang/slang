// `[vk::invariant]` must be accepted on every target and must not change the computed value.
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

struct VOut
{
    [vk::invariant] float4 pos;
};

VOut computePosition(float3 p)
{
    VOut o;
    o.pos = float4(p * 2.0 + 1.0, 1.0);
    return o;
}

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    VOut o = computePosition(float3(1.0, 2.0, 3.0));
    outputBuffer[0] = o.pos.x;
    outputBuffer[1] = o.pos.y;
    outputBuffer[2] = o.pos.z;
    outputBuffer[3] = o.pos.w;
}

//CHECK: 3.0
//CHECK-NEXT: 5.0
//CHECK-NEXT: 7.0
//CHECK-NEXT: 1.0
