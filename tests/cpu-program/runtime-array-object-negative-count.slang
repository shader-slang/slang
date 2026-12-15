//TEST:EXECUTABLE:-experimental-feature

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
    printf("before the allocation\n");
    let array = new RuntimeArrayObject<int>(getCount(3));
    printf("count %d\n", array.getCount());
    return 0;
}
