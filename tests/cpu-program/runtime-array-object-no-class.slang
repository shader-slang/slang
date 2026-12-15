//TEST:EXECUTABLE:-experimental-feature

// Checks that the references to a `RuntimeArrayObject` are counted in a program that declares no
// class and uses no COM interface, so that the array is the only reference-counted type in it.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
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
    printf("sum: %d\n", test());
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
