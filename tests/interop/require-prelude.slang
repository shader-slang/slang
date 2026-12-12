//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target glsl -entry computeMain -stage compute
// The prelude of this test is not WGSL, so Tint cannot compile the output.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target metal -entry computeMain -stage compute

// CHECK: #[compute]

[numthreads(1,1,1)]
void computeMain()
{
    __requirePrelude(R"(#[compute])");
}
