
// WGSL and Metal have no double, so there the 8-byte case uses uint64_t instead. As in
// tests/bugs/inf-float-literal.slang, the define takes a value because a bare Slang `-D`
// defines an empty macro that `#if` cannot evaluate, and both target groups expect the same
// output because `uint64_t` is also 8 bytes.
//TEST:COMPARE_COMPUTE(targets=all-wgpu-metal):-xslang -DSUPPORT_DOUBLE=1
//TEST:COMPARE_COMPUTE(targets=wgpu+metal):

#ifndef SUPPORT_DOUBLE
#define SUPPORT_DOUBLE 0
#endif

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name outputBuffer

RWStructuredBuffer<int> outputBuffer;


int getParamSize(uint3 v)
{
    return alignof(v);
}

// On some targets inout might be passed via a pointer.
// With "natural" layout size must be the same across all targets.
// The parameter passing semantic is "value in/value out", so the size
// will always be the size of the *value* regardless. So uint3 in this case.
int getParamSizeWithDirection(uint3 v)
{
    return alignof(v);
}

struct TestThis : IDefaultInitializable
{
    int getSize()
    {
        return alignof(This);
    }

    float a;
    int b[2];
};

static const float4 staticConstValueA = float4(-1);

[numthreads(8, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    const int idx = asint(dispatchThreadID.x);

#if SUPPORT_DOUBLE
    double doub = 13.0;
#else
    uint64_t doub = 13;
#endif
    uint16_t u16 = 10;

    uint3 vec = uint3(0);

    int size = 0;
    switch (idx)
    {
        case 0:     size = alignof(doub); break;
        case 1:     size = alignof(u16); break;
        case 2:     size = alignof(nullptr); break;
        case 3:     size = alignof(void); break;

        case 4:     size = getParamSizeWithDirection(vec); break;
        case 5:     size = getParamSize(vec); break;

        case 6:     size = alignof(staticConstValueA); break;
        case 7:
        {
            TestThis t;
            size = t.getSize();
            break;
        }
        default:    size = -1; break;
    }

    outputBuffer[idx] = size;
}
