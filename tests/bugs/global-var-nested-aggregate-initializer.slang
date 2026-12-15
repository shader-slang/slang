// A `static` variable whose initializer holds one constant aggregate inside another compiles
// for HLSL and C++. Those back ends emit a constant initializer as one expression, in which
// the inner aggregate has no declaration of its own, so it is folded into the aggregate that
// holds it.
//
// The first element of `state` holds an `Optional<Inner>`. Lowering `none` gives it an
// `Inner` placeholder and a false flag. The second element is the fallback returned by
// the first exchange. Its nonzero value keeps HLSL from omitting the entire initializer.

//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CPP): -target host-cpp -entry computeMain -stage compute -line-directive-mode none
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=BUF):-output-using-type

struct Inner
{
    int a;
    int b;
}

static Tuple<Optional<Inner>, int> state = { none, -1 };

// HLSL: state_0 = { { { int(0), int(0) }, false }, -1L };
// CPP: state_0 = { { { int(0), int(0) }, false }, int(-1) };

int exchange(Inner inner)
{
    int result = state._1;
    if (let previous = state._0)
        result = previous.a + previous.b;
    state._0 = inner;
    return result;
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Inner inner = { int(tid.x) + 3, 4 };
    outputBuffer[0] = exchange(inner);
    outputBuffer[1] = exchange(inner);
    // BUF: -1
    // BUF-NEXT: 7
}
