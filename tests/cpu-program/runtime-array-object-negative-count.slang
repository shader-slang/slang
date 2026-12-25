//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks that allocating an array object with a negative number of elements ends the program
// with an error. The allocator rejects every count whose object size does not fit in `size_t`
// in the same way, instead of allocating less memory than it initializes.

import slang.collections;

[noinline]
int getCount(int requested)
{
    return requested - 5;
}

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: an array object with -2 elements cannot be allocated
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("before the allocation\n");
    // CHECK-NEXT: before the allocation
    let array = new RuntimeArrayObject<int>(getCount(3));
    printf("count %d\n", array.getCount());
    return 0;
    // CHECK-NEXT: }
}
