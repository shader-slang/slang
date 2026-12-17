//TEST:SIMPLE(filecheck=CHECK): -target hlsl -profile sm_6_6 -entry main
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -profile sm_6_6 -entry main -DTEST_SIZED
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -profile sm_6_6 -entry main -DTEST_UNSIZED

// Exercise direct heap loads and matching typed handles for all three buffer spellings.
// Distinct heap indices identify each load in the emitted HLSL.
#if defined(TEST_SIZED)
typealias InputBuffer = __SizedStructuredBuffer<uint>;
typealias OutputBuffer = __SizedRWStructuredBuffer<uint>;
typealias InputBytes = __SizedByteAddressBuffer;
typealias OutputBytes = __SizedRWByteAddressBuffer;
#elif defined(TEST_UNSIZED)
typealias InputBuffer = __UnsizedStructuredBuffer<uint>;
typealias OutputBuffer = __UnsizedRWStructuredBuffer<uint>;
typealias InputBytes = __UnsizedByteAddressBuffer;
typealias OutputBytes = __UnsizedRWByteAddressBuffer;
#else
typealias InputBuffer = StructuredBuffer<uint>;
typealias OutputBuffer = RWStructuredBuffer<uint>;
typealias InputBytes = ByteAddressBuffer;
typealias OutputBytes = RWByteAddressBuffer;
#endif

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    InputBuffer src = ResourceDescriptorHeap[0];
    OutputBuffer dst = ResourceDescriptorHeap[1];
    InputBytes bytes = ResourceDescriptorHeap[2];
    OutputBytes outBytes = ResourceDescriptorHeap[3];

    DescriptorHandle<InputBuffer> srcHandle = ResourceDescriptorHeap[4];
    DescriptorHandle<OutputBuffer> dstHandle = ResourceDescriptorHeap[5];
    DescriptorHandle<InputBytes> bytesHandle = ResourceDescriptorHeap[6];
    DescriptorHandle<OutputBytes> outBytesHandle = ResourceDescriptorHeap[7];
    InputBuffer otherSrc = srcHandle;
    OutputBuffer otherDst = dstHandle;
    InputBytes otherBytes = bytesHandle;
    OutputBytes otherOutBytes = outBytesHandle;

    dst[0] = otherSrc[0];
    otherDst[0] = src[0];
    outBytes.Store(0, otherBytes.Load(0));
    otherOutBytes.Store(0, bytes.Load(0));
}

// CHECK-DAG: = StructuredBuffer<uint{{ *}}>(ResourceDescriptorHeap[0U])
// CHECK-DAG: = RWStructuredBuffer<uint{{ *}}>(ResourceDescriptorHeap[1U])
// CHECK-DAG: = ByteAddressBuffer(ResourceDescriptorHeap[2U])
// CHECK-DAG: = RWByteAddressBuffer(ResourceDescriptorHeap[3U])
// CHECK-DAG: = StructuredBuffer<uint{{ *}}>(ResourceDescriptorHeap[4U])
// CHECK-DAG: = RWStructuredBuffer<uint{{ *}}>(ResourceDescriptorHeap[5U])
// CHECK-DAG: = ByteAddressBuffer(ResourceDescriptorHeap[6U])
// CHECK-DAG: = RWByteAddressBuffer(ResourceDescriptorHeap[7U])
