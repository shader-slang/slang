// A `__global` variable keeps its initializer in its declaration on every target. When the
// initializer is exactly a constant of struct or array type, the declaration is emitted with the
// value of the constant as a brace list, not with the name of the constant's own declaration:
// NVRTC rejects a `__device__` variable whose initializer refers to another variable ("dynamic
// initialization is not supported for a __device__ variable").

//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:COMPARE_COMPUTE(targets=cuda+cpu, filecheck-buffer=BUF):-output-using-type

// `Pair` is the struct type of the constant `kPair`.
struct Pair
{
    int a;
    int b;
}

static const Pair kPair = { 1, 2 };
static const int kTable[4] = { 5, 6, 7, 8 };

__global Pair gPair = kPair;
__global int gTable[4] = kTable;

// CUDA: __device__ Pair_0 gPair_0 = { int(1), int(2) };
// CUDA: __device__ FixedArray<int, 4> gTable_0 = { {
// CUDA-NEXT: int(5), int(6), int(7), int(8)

// `weigh` takes a whole `Pair`, so that `kPair` has a declaration of its own in the output as well.
// It returns `pair.a * scale + pair.b`.
int weigh(Pair pair, int scale)
{
    return pair.a * scale + pair.b;
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int index = int(tid.x);
    outputBuffer[0] = gPair.a * 10 + gPair.b;
    outputBuffer[1] = gTable[index + 3];
    outputBuffer[2] = weigh(kPair, index + 3);
    outputBuffer[3] = kTable[index + 1];
    // BUF: 12
    // BUF-NEXT: 8
    // BUF-NEXT: 5
    // BUF-NEXT: 6
}
