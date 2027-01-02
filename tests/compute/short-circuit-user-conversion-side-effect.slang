//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type -compile-arg -O0

// A user-defined implicit conversion calls its initializer, which can have side effects. `&&`
// and `?:` must keep such a conversion behind its branch: here `Flag` converts to `uint` by
// incrementing element 3, so the counter records how many conversions actually ran.

//TEST_INPUT:ubuffer(data=[0 5 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

// Wraps the value read by the side-effecting implicit conversion to `uint`, which is how the
// test observes whether a skipped operand ran.
struct Flag
{
    uint v;
};

extension uint
{
    __implicit_conversion(1)
    __init(Flag f)
    {
        outputBuffer[3] = outputBuffer[3] + 1u;
        this = f.v;
    }
}

[numthreads(1, 1, 1)]
void computeMain()
{
    uint a = outputBuffer[0];
    Flag f = { outputBuffer[1] };
    uint r = 0u;

    // `a` is zero: the conversion in the right operand must not run.
    if (a > 0u && f + 1u > 0u)
        r += 1u;

    // The left side is true; the conversion runs (counter 1) and yields true.
    if (a == 0u && f + 1u > 0u)
        r += 2u;

    // The unselected arm of the conditional must not run its conversion.
    uint t = (a > 0u) ? (f + 1u) : 7u;

    // The selected arm runs the conversion (counter 2) and produces 6.
    uint u = (a == 0u) ? (f + 1u) : 0u;

    outputBuffer[2] = r + t + u;

    // CHECK: type: uint32_t
    // CHECK-NEXT: 0
    // CHECK-NEXT: 5
    // CHECK-NEXT: 15
    // CHECK-NEXT: 2
}
