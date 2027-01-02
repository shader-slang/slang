//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks a global variable that holds an array object. The initializer of the variable
// allocates the array, so the generated C++ names the function that destroys the array before
// any function is defined. Assigning another array to the variable releases the first one.

import slang.collections;

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

static RuntimeArrayObject<int> gValues = new RuntimeArrayObject<int>(3);

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    gValues[1] = 5;
    printf("first array: %d %d\n", gValues.getCount(), gValues[1]);
    // CHECK-NEXT: first array: 3 5
    gValues = new RuntimeArrayObject<int>(6);
    printf("second array: %d %d\n", gValues.getCount(), gValues[1]);
    // CHECK-NEXT: second array: 6 0
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 1
    return 0;
    // CHECK-NEXT: }
}
