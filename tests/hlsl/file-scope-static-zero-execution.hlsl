//TEST:COMPARE_COMPUTE(targets=cpu+vk+dx11+dx12, filecheck-buffer=CHECK): -source-language hlsl -output-using-type

#pragma warning(disable:30816) // Exercise HLSL struct inheritance.

// The inherited field must start at zero even though it is declared on the base.
struct Base
{
    uint first;
};

// Check both the derived field and the inherited field in a standalone value and an array.
struct Pair : Base
{
    float second;
};

namespace Counters
{
    static uint index;
}

// The initial enum value must be Idle when the shader skips the assignment to Active.
enum Mode { Idle = 0, Active = 7 };
static Mode mode;
static bool gEnabled;
static int3 gOffset;
static float2x2 gScale;
static Pair gPair;
static uint gTable[4];
static Pair gPairs[2];
static uint gLarge[1000];

// Supply zero at dispatch so the compiler must preserve the conditional writes
// but the shader reads the initial values of the file- and namespace-scope statics.
//TEST_INPUT:cbuffer(data=[0 0 0 0]):name=Params
cbuffer Params
{
    uint gate;
};

// Start each slot at 99 so a missing write cannot pass as a zero.
//TEST_INPUT:ubuffer(data=[99 99 99 99 99 99 99 99 99 99 99], stride=4):out,name=output
RWStructuredBuffer<uint> output;

[numthreads(1, 1, 1)]
void computeMain()
{
    if (gate != 0)
    {
        Counters::index = 7;
        mode = Mode::Active;
        gEnabled = true;
        gOffset = int3(1, 2, 3);
        gScale = float2x2(1, 2, 3, 4);
        gPair.first = 5;
        gPair.second = 6;
        gTable[2] = 8;
        gPairs[1].first = 9;
        gLarge[500] = 13;
    }

    output[0] = Counters::index + uint(mode);
    output[1] = gEnabled ? 1 : 0;
    output[2] = uint(gOffset.x + gOffset.y + gOffset.z);
    output[3] = uint(gScale[0][1] + gScale[1][0]);
    output[4] = gPair.first;
    output[5] = uint(gPair.second);
    output[6] = gTable[2];
    output[7] = gPairs[1].first;

    // This nonzero result distinguishes a successful dispatch from an all-zero buffer.
    output[8] = 1234;

    // Read two untouched elements and a dynamically indexed element of the large array.
    output[9] = gTable[3] + gPairs[0].first;
    output[10] = gLarge[(gate % 500) + 500];
}

// CHECK: type: uint32_t
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1234{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
