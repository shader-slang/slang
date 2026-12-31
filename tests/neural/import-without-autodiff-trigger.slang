// This shader has no autodiff trigger. The precompiled neural module must
// retain its derivative implementations through its serialized builtin dependency.
//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -stage compute -entry computeMain -experimental-feature

import slang.neural;

typealias Vec3 = InlineVector<float, 3>;

RWStructuredBuffer<float> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float[3] arr = {-1.0, 0.0, 2.5};
    let input = Vec3(arr);

    let viaTanh = TanhActivation<float>().eval<Vec3>(input);
    let viaExp = ExpActivation<float>().eval<Vec3>(input);
    let viaSine = SineActivation<float>().eval<Vec3>(input);
    let viaRelu = ReLU<float>().eval<Vec3>(input);

    outBuf[tid.x] = viaTanh[0] + viaExp[1] + viaSine[2] + viaRelu[0];
}

// CHECK: OpEntryPoint
