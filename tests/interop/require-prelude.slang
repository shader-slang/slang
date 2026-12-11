//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target metal -entry computeMain -stage compute

// CHECK: #[compute]

[numthreads(1,1,1)]
void computeMain()
{
    __requirePrelude(R"(#[compute])");
}
