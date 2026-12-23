//TEST:COMPILE: tests/serialization/test-14951-implicit-subtest-order.slang -o tests/serialization/test-14951-implicit-chain-boundary.slang-module
//DISABLE_TEST:SIMPLE: -dump-module tests/serialization/test-14951-implicit-chain-boundary.slang-module
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK, targets=cpu): -xslang -r -xslang tests/serialization/test-14951-implicit-chain-boundary.slang-module

// The first line writes the module that the third line links, and the
// second line does not run, so the default order has to carry the third
// line past a skipped line and across the gather boundary of a
// `targets=` line: gathering appends the target test after the plain
// lines, and the chain follows the gathered order. The module that the
// first line compiles is deliberately slow (see the file it compiles),
// so a missing order shows as a failure of the link. As with the other
// order tests, the race needs more than one test server to show, a
// stale module in the tree hides it, and a default run retries the
// failure once the first attempt wrote the module.

import test_14951_implicit_subtest_order;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int index = (int)dispatchThreadID.x;
    S0 a;
    a.x = index;
    a.y = 1;
    a.z = 2;
    a.w = 3;
    S0 b;
    b.x = 2;
    b.y = 3;
    b.z = 5;
    b.w = 7;
    outputBuffer[index] = step0(a, b).x;
}

// CHECK: 50
// CHECK: 84
// CHECK: B8
// CHECK: EC
