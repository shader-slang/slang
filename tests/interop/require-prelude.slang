//TEST:SIMPLE(filecheck=CHECK): -target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute
// TODO(triage): The test emits the prelude `#[compute]` into Metal code on purpose, and the Metal compiler
// rejects it ("invalid preprocessing directive"). Decide if `no-downstream-validation` is the permanent answer.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target metal

// CHECK: #[compute]

[numthreads(1,1,1)]
void computeMain()
{
    __requirePrelude(R"(#[compute])");
}