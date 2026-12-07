//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target hgbc

// A ray dispatch's recursion depth is a pipeline setting, so it must be a positive compile-time
// constant.

import slang.pipeline_rt;

[shader("raygeneration")]
void generate()
{}

[host]
void nonConstant(uint recursionDepth)
{
    __dispatchRays(generate, uint3(1, 1, 1), recursionDepth)();
}

[host]
void zeroDepth()
{
    __dispatchRays(generate, uint3(1, 1, 1), 0)();
}

// CHECK: expression does not evaluate to a compile-time constant
// CHECK: recursion depth must be a positive uint constant
