// The test shader has no `NodeDispatchGrid` attribute on purpose, and DXC rejects a broadcasting node without it.
//TEST:SIMPLE(diag=CHECK,exit-code=0,non-exhaustive,no-downstream-validation): -target hlsl -stage node -entry main -profile lib_6_8 -experimental-feature

// Test that an unresolved NodeLaunch attribute does not cascade into missing
// NodeLaunch or numthreads diagnostics.

[shader("node")]
[NodeLaunch("broadcasting")]
//CHECK: unknown attribute 'NodeLaunch'
//CHECK-NOT: must specify a '[NodeLaunch]' attribute
//CHECK-NOT: must specify a '[numthreads]' attribute
void main()
{
}
