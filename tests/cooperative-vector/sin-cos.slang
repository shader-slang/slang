//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK):-render-feature cooperative-vector -output-using-type
//TEST:COMPARE_COMPUTE(targets=dx12, filecheck-buffer=CHECK):-render-feature cooperative-vector -output-using-type -profile cs_6_9 -Xdxc -Vd
//TEST:COMPARE_COMPUTE(targets=cuda+cpu, filecheck-buffer=CHECK):-output-using-type

// SPIR-V must apply Sin and Cos to scalars, never to a cooperative vector.
//TEST:SIMPLE(filecheck=SCALAR):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=NOVEC):-target spirv-asm -entry computeMain -stage compute

// SCALAR: OpExtInst %float %{{[0-9]+}} Sin
// SCALAR: OpExtInst %float %{{[0-9]+}} Cos

// NOVEC-NOT: OpExtInst %{{[0-9]+}} %{{[0-9]+}} Sin
// NOVEC-NOT: OpExtInst %{{[0-9]+}} %{{[0-9]+}} Cos
// NOVEC: OpFunctionEnd

// CHECK: type: float
// CHECK-NEXT: 0.000000
// CHECK-NEXT: 0.841471
// CHECK-NEXT: 0.909297
// CHECK-NEXT: 0.141120
// CHECK-NEXT: 1.000000
// CHECK-NEXT: 0.540302
// CHECK-NEXT: -0.416147
// CHECK-NEXT: -0.989992

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

//TEST_INPUT:ubuffer(data=[0.0 1.0 2.0 3.0], stride=4),name=input
ByteAddressBuffer input;

[numthreads(1, 1, 1)]
void computeMain()
{
    CoopVec<float, 4> vec = coopVecLoad<4, float>(input);

    // SPV_NV_cooperative_vector does not allow the GLSL.std.450 Sin and Cos instructions on
    // cooperative vectors. The SPIR-V target must compute them one element at a time.
    CoopVec<float, 4> s = sin(vec);
    CoopVec<float, 4> c = cos(vec);

    for (int i = 0; i < 4; ++i)
    {
        outputBuffer[i] = s[i];
        outputBuffer[4 + i] = c[i];
    }
}
