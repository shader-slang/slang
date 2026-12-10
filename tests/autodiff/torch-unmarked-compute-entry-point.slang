//TEST:SIMPLE(filecheck=CHECK): -target torch -line-directive-mode none

// An unmarked compute entry point has no Torch binding. Its parameter has no
// shader layout on this target, so compile it without the layout-dependent passes.
RWStructuredBuffer<uint> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[0] = tid.x;
}

// CHECK-NOT: computeMain
// CHECK: PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
// CHECK-NEXT: }
// CHECK-NOT: computeMain
