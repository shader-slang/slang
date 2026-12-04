//DISABLE_TEST:SIMPLE(filecheck=CHECK): -target glsl -stage compute -entry computeMain
// CHECK: vec4(0.0

//DISABLE_TEST(compute, vulkan):COMPARE_COMPUTE_EX(targets=vk, filecheck-buffer=BUF): -compute -entry computeMain
//DISABLE_TEST(compute, vulkan):COMPARE_COMPUTE_EX(targets=vk, filecheck-buffer=BUF): -compute -entry computeMain
//DISABLE_TEST(compute, vulkan):COMPARE_COMPUTE_EX(targets=cpu, filecheck-buffer=BUF): -compute -entry computeMain
//DISABLE_TEST(smoke,compute):COMPARE_COMPUTE_EX(targets=dx12, filecheck-buffer=BUF): -compute -entry computeMain -profile sm_6_2

import glsl;

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

__generic<T>
struct idefault1 : IDefaultInitializable
{
    vector<T,4> data;
};

[numthreads(1, 1, 1)]
void computeMain(int3 dispatchThreadID: SV_DispatchThreadID)
{
    // BUF: 1
    idefault1<float> default1;

    outputBuffer[0] = true
        && default1.data[0] == 0
        && default1.data[1] == 0
        && default1.data[2] == 0
        && default1.data[3] == 0
    ;
}
