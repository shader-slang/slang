//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that the allocator of the host C++ prelude rejects an element count whose object size
// does not fit in `size_t`. `RuntimeArrayObject<T>` takes its count as an `int`, which is too
// small for such a count on a 64-bit host, so the test calls the allocator directly.

import slang.collections;

RuntimeArrayObject<int> allocateInts(int64_t count)
{
    __intrinsic_asm "slang_allocRuntimeArrayObject<int32_t, &slang_freeRuntimeArrayObject<int32_t>>($0)";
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
