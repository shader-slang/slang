//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type -compile-arg -O0

// A property read invokes its accessor, which can have side effects. `&&`, `||` and `?:` must
// keep such a read behind the branch that guards it; treating it like a plain field read would
// evaluate the accessor eagerly when the guard decides the result.
//
// The `probe` accessor increments element 3 every time it runs. Only the `||` on the second
// line evaluates its right operand early (left side false), and the trailing `b.probe` is
// unconditional, so the final counter is 2. Neither conditional expression evaluates the
// accessor in its unselected arm or on its unevaluated condition.

//TEST_INPUT:ubuffer(data=[0 5 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

extension uint
{
    property probe : bool
    {
        get
        {
            outputBuffer[3] = outputBuffer[3] + 1;
            return this != 0;
        }
    }
}

[numthreads(1, 1, 1)]
void computeMain()
{
    uint a = outputBuffer[0];
    uint b = outputBuffer[1];
    uint r = 0;

    if (a > 0u && b.probe)
        r += 1u;
    if (a > 0u || b.probe)
        r += 2u;

    uint t = (a > 0u) ? (b.probe ? 4u : 8u) : 16u;
    bool fromSelectedArm = (a == 0u) ? true : b.probe;
    bool fromUnselectedArm = (a > 0u) ? b.probe : false;
    r += t;
    r += fromSelectedArm ? 1000u : 0u;
    r += fromUnselectedArm ? 2000u : 0u;

    outputBuffer[2] = r;
    outputBuffer[4] = outputBuffer[3];
    outputBuffer[5] = b.probe ? 1u : 0u;
    outputBuffer[3] = outputBuffer[3] + 100u;

    // CHECK: type: uint32_t
    // CHECK-NEXT: 0
    // CHECK-NEXT: 5
    // CHECK-NEXT: 1018
    // CHECK-NEXT: 102
    // CHECK-NEXT: 1
    // CHECK-NEXT: 1
}
