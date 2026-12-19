//TEST:SIMPLE(diag=diag): -stage compute -entry computeMain -target spirv

RWStructuredBuffer<float> mutable_float_buffer;
RWStructuredBuffer<uint> mutable_uint_buffer;

StructuredBuffer<float> constant_float_buffer;
StructuredBuffer<uint> constant_uint_buffer;

// Taking a pointer to a *mutable* structured-buffer element via `__getAddress` is
// allowed; taking one from a read-only `StructuredBuffer` is not
// (shader-slang/slang#12581). The `&` spelling is gone with the operator's removal,
// so this covers the `__getAddress` form only.
[shader("compute")]
[numthreads(1,1,1)]
void computeMain(uint3 threadId : SV_DispatchThreadID)
{
    float* mutablePtr1 = __getAddress(mutable_float_buffer[threadId.x]);

    InterlockedAdd(mutable_uint_buffer[threadId.x], 1);

    // Constant pointers arent a thing in slang
    float* ptr1 = __getAddress(constant_float_buffer[threadId.x]);
//diag:           ^^^^^^^^^^^^ invalid __getAddress usage
//diag:           ^^^^^^^^^^^^ '__getAddress' cannot take the address of this expression: it does not name addressable storage, or it names function-local storage on a target that does not support that.

    float* ptr2 = __getAddress(constant_float_buffer[threadId.x]);
//diag:           ^^^^^^^^^^^^ invalid __getAddress usage
//diag:           ^^^^^^^^^^^^ '__getAddress' cannot take the address of this expression: it does not name addressable storage, or it names function-local storage on a target that does not support that.

    InterlockedAdd(constant_uint_buffer[0], 1);
//diag:                                ^ argument must be l-value
//diag:                                ^ argument passed to parameter '0' must be l-value.
}
