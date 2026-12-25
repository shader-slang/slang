//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks that the allocator of an array object rejects an element count whose object size does
// not fit in `size_t`. `RuntimeArrayObject<T>` takes its count as an `int`, which is too small
// for such a count on a 64-bit host, so the test reaches the allocator with a 64-bit count:
// host C++ calls the allocator of the host C++ prelude directly, and the LLVM back end, whose
// allocator is a function of `slang-rt` that the generated code calls for the instruction,
// emits the instruction with such a count.

import slang.collections;

__intrinsic_op(allocRuntimeArrayObject)
RuntimeArrayObject<int> allocateIntsWithLongCount(int64_t count);

RuntimeArrayObject<int> allocateInts(int64_t count)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_allocRuntimeArrayObject<int32_t, &slang_freeRuntimeArrayObject<int32_t>>($0)";
    case llvm:
        return allocateIntsWithLongCount(count);
    }
}

[noinline]
int64_t getCount(int shift)
{
    return int64_t(1) << shift;
}

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: an array object with 4611686018427387904 elements cannot be allocated
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("before the allocation\n");
    // CHECK-NEXT: before the allocation
    let array = allocateInts(getCount(62));
    printf("count %d\n", array.getCount());
    return 0;
    // CHECK-NEXT: }
}
