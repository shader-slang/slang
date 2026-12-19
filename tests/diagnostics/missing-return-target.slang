//TEST:SIMPLE(diag=CHECK_NOT_SUPP): -entry computeMain -stage compute -target spirv
//TEST:SIMPLE(diag=CHECK_NOT_SUPP): -entry computeMain -stage compute -target glsl
//TEST:SIMPLE(diag=CHECK_NOT_SUPP): -entry computeMain -stage compute -target wgsl

//TEST:SIMPLE(diag=CHECK_SUPP,exit-code=0):
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3507: 'func_0': Not all control paths return a value
//TEST:SIMPLE(diag=CHECK_SUPP,exit-code=0,no-downstream-validation): -entry computeMain -stage compute -target hlsl
//TEST:SIMPLE(diag=CHECK_SUPP,exit-code=0): -entry computeMain -stage compute -target metal
// TODO: Remove `no-downstream-validation` when the C++ output is valid.
// The test function has no return on purpose. MSVC: error C4716: 'func_0': must return a value
//TEST:SIMPLE(diag=CHECK_SUPP,exit-code=0,no-downstream-validation): -entry computeMain -stage compute -target cpp
//TEST:SIMPLE(diag=CHECK_SUPP,exit-code=0): -entry computeMain -stage compute -target cuda

// Some compilation targets allow missing returns while some do not.
// This test ensures that either errors and warnings are emitted appropriately.

RWStructuredBuffer<uint> out;

//CHECK_SUPP: non-void function does not return in all cases
uint func()
/*CHECK_NOT_SUPP:
     ^^^^ non-void function does not return in all cases
     ^^^^ non-void function must return
     ^^^^ non-void function must return in all cases for target
*/
{
}

[shader("compute")]
void computeMain()
{
    out[0] = func();
}
