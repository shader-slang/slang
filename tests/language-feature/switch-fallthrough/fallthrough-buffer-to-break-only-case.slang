// fallthrough-buffer-to-break-only-case.slang
//
// Test fall-through into a case that does nothing but break, where the variable is a buffer. GLSL
// can't store a buffer in a local variable, so unlike other types this one still has to be promoted
// to SSA form, which lets Slang turn it into a choice between the two buffers.

//TEST:SIMPLE(filecheck=CHECK): -target glsl -entry computeMain -stage compute

// CHECK: void main()
// CHECK-DAG: = {{.*}}first{{.*}}._data[
// CHECK-DAG: = {{.*}}second{{.*}}._data[

RWStructuredBuffer<uint> first;
RWStructuredBuffer<uint> second;
RWStructuredBuffer<uint> outputBuffer;

[shader("compute")]
[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint tid = dispatchThreadID.x;
    RWStructuredBuffer<uint> buffer = first;
    switch (tid)
    {
    case 0:
        buffer = second;
        // Fall through
    default:
        break;
    }
    outputBuffer[tid] = buffer[tid];
}
