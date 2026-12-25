//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks that the references to a `RuntimeArrayObject` are counted in a program that declares no
// class and uses no COM interface, so that the array is the only reference-counted type in it.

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

[noinline]
int sum(RuntimeArrayObject<int> array)
{
    int result = 0;
    for (int i = 0; i < array.getCount(); i++)
        result += array[i];
    return result;
}

[noinline]
int test()
{
    let array = new RuntimeArrayObject<int>(4);
    for (int i = 0; i < array.getCount(); i++)
        array[i] = i + 1;
    return sum(array);
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("sum: %d\n", test());
    // CHECK-NEXT: sum: 10
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
