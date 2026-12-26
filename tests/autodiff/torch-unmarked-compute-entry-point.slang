//TEST:SIMPLE(filecheck=CHECK): -target torch -line-directive-mode none

// The compute entry point takes a system-value parameter but has no Torch
// binding. Only the function marked [TorchEntryPoint] should be exported.
RWStructuredBuffer<uint> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[0] = tid.x;
}

[TorchEntryPoint]
int twice(int x)
{
    return x * 2;
}

// CHECK-NOT: computeMain
// CHECK: PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
// CHECK-NEXT: m.def("twice", &twice, "twice");
// CHECK-NEXT: }
// CHECK-NOT: computeMain
