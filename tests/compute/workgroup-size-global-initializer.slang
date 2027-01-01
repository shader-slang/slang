//TEST:COMPARE_COMPUTE(targets=cuda+cpu+metal+vk+wgpu, filecheck-buffer=CHECK):-output-using-type

// Globals initialized from WorkgroupSize() hold the size of the running entry point.

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

static int mutableSize = WorkgroupSize().x;
static const int constantSize = WorkgroupSize().y;

// CHECK: 5
// CHECK: 2
[numthreads(5, 2, 1)]
void computeMain(uint gi: SV_GroupIndex)
{
    if (gi == 0)
    {
        outputBuffer[0] = mutableSize;
        outputBuffer[1] = constantSize;
    }
}
