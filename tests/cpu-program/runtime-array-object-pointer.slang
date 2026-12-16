//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks `RuntimeArrayObject<T>.getElementPointer`, which gives native code access to the
// elements: the C function `memcpy` copies elements between two arrays through such pointers,
// and Slang code reads and writes elements through one. An array that is only used through a
// pointer to one of its elements stays alive until the last use of the pointer.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

/// Copy `count` elements from `source` to `destination` with the C function `memcpy`.
void copyInts(Ptr<int> destination, Ptr<int> source, int count)
{
    __intrinsic_asm "memcpy($0, $1, size_t($2) * sizeof(int32_t))";
}

[noinline]
RuntimeArrayObject<int> makeInts(int count)
{
    let array = new RuntimeArrayObject<int>(count);
    for (int i = 0; i < count; i++)
        array[i] = i + 1;
    return array;
}

[noinline]
int sumThrough(Ptr<int> pointer, int count)
{
    int sum = 0;
    for (int i = 0; i < count; i++)
        sum += pointer[i];
    return sum;
}

[noinline]
Ptr<int> pointerToSecond(RuntimeArrayObject<int> array)
{
    return array.getElementPointer(1);
}

struct View
{
    Ptr<int> pointer;
    int count;
}

int testNativeCopy()
{
    let source = makeInts(4);
    let destination = new RuntimeArrayObject<int>(4);
    copyInts(destination.getElementPointer(0), source.getElementPointer(0), 4);
    // A pointer to a later element gives access to the elements from there on.
    copyInts(destination.getElementPointer(0), source.getElementPointer(2), 2);
    return destination[0] * 1000 + destination[1] * 100 + destination[2] * 10 + destination[3];
}

int testTemporary()
{
    // The array is a temporary whose only use is the pointer.
    return sumThrough(makeInts(5).getElementPointer(0), 5);
}

int testWrite()
{
    let array = makeInts(3);
    let pointer = array.getElementPointer(1);
    pointer[0] = 20;
    pointer[1] = 30;
    return array[0] + array[1] + array[2];
}

int testStoredPointer()
{
    let array = makeInts(4);
    View view;
    view.pointer = array.getElementPointer(0);
    view.count = array.getCount();
    let sum = sumThrough(view.pointer, view.count);
    // The program uses the array after its last use of the pointer, which keeps the array
    // alive while the struct holds the pointer.
    return sum + array.getCount();
}

int testReturnedPointer()
{
    let array = makeInts(4);
    let pointer = pointerToSecond(array);
    let sum = sumThrough(pointer, 3);
    return sum + array.getCount();
}

int testEnd()
{
    // A pointer to the end of the array is valid and gives access to no element.
    let array = makeInts(4);
    return sumThrough(array.getElementPointer(4), 0) + sumThrough(array.getElementPointer(3), 1);
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("native copy: %d, live objects: %d\n", testNativeCopy(), int(liveObjectCount()));
    // CHECK-NEXT: native copy: 3434, live objects: 0
    printf("temporary: %d, live objects: %d\n", testTemporary(), int(liveObjectCount()));
    // CHECK-NEXT: temporary: 15, live objects: 0
    printf("write: %d, live objects: %d\n", testWrite(), int(liveObjectCount()));
    // CHECK-NEXT: write: 51, live objects: 0
    printf("stored pointer: %d, live objects: %d\n", testStoredPointer(), int(liveObjectCount()));
    // CHECK-NEXT: stored pointer: 14, live objects: 0
    printf(
        "returned pointer: %d, live objects: %d\n",
        testReturnedPointer(),
        int(liveObjectCount()));
    // CHECK-NEXT: returned pointer: 13, live objects: 0
    printf("end: %d, live objects: %d\n", testEnd(), int(liveObjectCount()));
    // CHECK-NEXT: end: 4, live objects: 0
    return 0;
    // CHECK-NEXT: }
}
