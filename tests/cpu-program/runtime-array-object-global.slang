//TEST:EXECUTABLE:-experimental-feature

// Checks a global variable that holds an array object. The initializer of the variable
// allocates the array, so the generated C++ names the function that destroys the array before
// any function is defined. Assigning another array to the variable releases the first one.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

static RuntimeArrayObject<int> gValues = new RuntimeArrayObject<int>(3);

export __extern_cpp int main()
{
    gValues[1] = 5;
    printf("first array: %d %d\n", gValues.getCount(), gValues[1]);
    gValues = new RuntimeArrayObject<int>(6);
    printf("second array: %d %d\n", gValues.getCount(), gValues[1]);
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
