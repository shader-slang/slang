//TEST:SIMPLE(diag=CHECK): -target hlsl -profile sm_6_6 -entry main

// A handle to an unsized buffer must be rejected when the destination requires a sized buffer.

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    DescriptorHandle<__UnsizedStructuredBuffer<uint>> handle = ResourceDescriptorHeap[0];
    __SizedStructuredBuffer<uint> sized = handle;
//CHECK:                                  ^^^^^^ E30019
//CHECK:                                  ^^^^^^ expected an expression of type 'StructuredBuffer<uint, DefaultDataLayout>', got 'DescriptorHandle<__UnsizedStructuredBuffer<uint, DefaultDataLayout>>'
}
