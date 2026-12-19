//TEST:SIMPLE(filecheck=MTL):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=LIB):-target metallib -entry computeMain -stage compute
//TEST:COMPARE_COMPUTE(targets=vk+metal, filecheck-buffer=BUF):-output-using-type

// Atomic operations on a single element of a vector. Metal does not allow
// taking the address of a vector element, so the pointer to the vector is
// cast to the atomic element type and offset by the element index.

//TEST_INPUT:ubuffer(data=[1 2 3 4 5 6 7 8], stride=16):name=vectorBuffer
RWStructuredBuffer<uint4> vectorBuffer;

struct Packed
{
    uint3 value;
    uint other;
}

//TEST_INPUT:ubuffer(data=[1 2 3 4], stride=16):name=packedBuffer
RWStructuredBuffer<Packed> packedBuffer;

groupshared uint2 sharedVector;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint groupIndex : SV_GroupIndex)
{
    if (groupIndex == 0)
    {
        sharedVector = uint2(0, 0);
    }
    AllMemoryBarrierWithGroupSync();

    //MTL: atomic_fetch_add_explicit((((atomic_uint device*)({{.*}}vectorBuffer{{.*}})) + (int(1)))
    //LIB: call {{.*}}.atomic.global.add.u.i32
    InterlockedAdd(vectorBuffer[0].y, 1U);

    //MTL: atomic_fetch_max_explicit((((atomic_uint device*)({{.*}}vectorBuffer{{.*}})) + (int(2)))
    //LIB: call {{.*}}.atomic.global.max.u.i32
    InterlockedMax(vectorBuffer[1].z, groupIndex + 10U);

    //MTL: atomic_fetch_add_explicit((((atomic_uint device*)({{.*}}packedBuffer{{.*}})) + (int(2)))
    //LIB: call {{.*}}.atomic.global.add.u.i32
    InterlockedAdd(packedBuffer[0].value.z, 2U);

    //MTL: atomic_fetch_add_explicit((((atomic_uint threadgroup*)({{.*}}sharedVector{{.*}})) + (int(0)))
    //LIB: call {{.*}}.atomic.local.add.u.i32
    InterlockedAdd(sharedVector.x, 1U);

    //MTL: atomic_fetch_or_explicit((((atomic_uint threadgroup*)({{.*}}sharedVector{{.*}})) + (int(1)))
    //LIB: call {{.*}}.atomic.local.or.u.i32
    InterlockedOr(sharedVector.y, 1U << groupIndex);

    AllMemoryBarrierWithGroupSync();

    if (groupIndex == 0)
    {
        // BUF: 1
        outputBuffer[0] = vectorBuffer[0].x;
        // BUF-NEXT: 6
        outputBuffer[1] = vectorBuffer[0].y;
        // BUF-NEXT: 13
        outputBuffer[2] = vectorBuffer[1].z;
        // BUF-NEXT: 8
        outputBuffer[3] = vectorBuffer[1].w;
        // BUF-NEXT: 2
        outputBuffer[4] = packedBuffer[0].value.y;
        // BUF-NEXT: 11
        outputBuffer[5] = packedBuffer[0].value.z;
        // BUF-NEXT: 4
        outputBuffer[6] = sharedVector.x;
        // BUF-NEXT: 15
        outputBuffer[7] = sharedVector.y;
    }
}
