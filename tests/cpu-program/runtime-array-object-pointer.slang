//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks `RuntimeArrayObject<T>.pin` and `unpin`, which give native code access to the
// elements: the C function `memcpy` copies elements between two pinned arrays, and Slang code
// reads and writes elements through the pointer that `pin` returns. A pinned array object stays
// alive until it is unpinned, whatever the program does with the pointer and with its
// references to the array object.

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

__extern_cpp Ptr<void> memcpy(Ptr<int> destination, Ptr<int> source, uintptr_t size);

/// Copy `count` elements from `source` to `destination` with the C function `memcpy`.
void copyInts(Ptr<int> destination, Ptr<int> source, int count)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "memcpy($0, $1, size_t($2) * sizeof(int32_t))";
    case llvm:
        memcpy(destination, source, uintptr_t(count) * sizeof(int));
    }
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
uint readThroughUnsigned(Ptr<uint> pointer)
{
    return pointer[0];
}

// The pointers into the two array objects that `main` pins and never unpins. The program holds
// them until it ends, so a leak checker finds both array objects in use at that time and
// reports no leak, which lets the test run under one.
static Ptr<int> gPinnedArray;
static Ptr<uint> gPinnedTemporary;

// Reads through the two pointers above. The function is not inlined into `main`, which stores
// the pointers, so an optimizing compiler cannot replace the variables with the stored values
// and remove them.
[noinline]
int sumThroughPinnedPointers()
{
    return sumThrough(gPinnedArray, 4) + int(readThroughUnsigned(gPinnedTemporary));
}

[noinline]
Ptr<int> pinNewArray(int count)
{
    // The function gives up its reference when it returns, so the pin is all that keeps the
    // array object alive.
    let array = makeInts(count);
    return array.pin();
}

int testNativeCopy()
{
    let source = makeInts(4);
    let destination = new RuntimeArrayObject<int>(4);
    let sourcePointer = source.pin();
    let destinationPointer = destination.pin();
    copyInts(destinationPointer, sourcePointer, 4);
    // A pointer to a later element gives access to the elements from there on.
    copyInts(destinationPointer, sourcePointer + 2, 2);
    source.unpin();
    destination.unpin();
    return destination[0] * 1000 + destination[1] * 100 + destination[2] * 10 + destination[3];
}

int testWrite()
{
    let array = makeInts(3);
    let pointer = array.pin() + 1;
    pointer[0] = 20;
    pointer[1] = 30;
    array.unpin();
    return array[0] + array[1] + array[2];
}

int testCastPointer()
{
    let array = makeInts(4);
    let pointer = Ptr<uint>(array.pin() + 3);
    let value = readThroughUnsigned(pointer);
    array.unpin();
    return int(value);
}

int testUniqueness()
{
    // The digits of the result tell whether the variable holds the only reference: 1 for yes
    // and 2 for no. A pin counts as a reference, and the array object stays pinned until both
    // pins have ended.
    var array = makeInts(2);
    int result = __isUniquelyReferenced(array) ? 1 : 2;
    let first = array.pin();
    result = result * 10 + (__isUniquelyReferenced(array) ? 1 : 2);
    let second = array.pin();
    second[0] = 8;
    array.unpin();
    result = result * 10 + (__isUniquelyReferenced(array) ? 1 : 2);
    first[1] = 9;
    array.unpin();
    result = result * 10 + (__isUniquelyReferenced(array) ? 1 : 2);
    return result * 100 + array[0] * 10 + array[1];
}

int testReplacedVariable()
{
    // The variable gives up its reference to the pinned array object when it gets another
    // one, and the program unpins the array object through a second reference to it.
    var array = makeInts(2);
    let pinned = array;
    let pointer = array.pin();
    array = makeInts(3);
    let sum = sumThrough(pointer, 2) + array.getCount();
    pinned.unpin();
    return sum;
}

int testEnd()
{
    // A pointer to the end of the elements is valid and gives access to no element. The pointer
    // of an array object without elements is such a pointer.
    let array = makeInts(4);
    let empty = new RuntimeArrayObject<int>(0);
    let pointer = array.pin();
    let emptyPointer = empty.pin();
    copyInts(emptyPointer, pointer + 4, 0);
    let sum =
        sumThrough(pointer + 4, 0) + sumThrough(pointer + 3, 1) + sumThrough(emptyPointer, 0);
    array.unpin();
    empty.unpin();
    return sum;
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("native copy: %d, live objects: %d\n", testNativeCopy(), int(liveObjectCount()));
    // CHECK-NEXT: native copy: 3434, live objects: 0
    printf("write: %d, live objects: %d\n", testWrite(), int(liveObjectCount()));
    // CHECK-NEXT: write: 51, live objects: 0
    printf("cast pointer: %d, live objects: %d\n", testCastPointer(), int(liveObjectCount()));
    // CHECK-NEXT: cast pointer: 4, live objects: 0
    printf("uniqueness: %d, live objects: %d\n", testUniqueness(), int(liveObjectCount()));
    // CHECK-NEXT: uniqueness: 122189, live objects: 0
    printf(
        "replaced variable: %d, live objects: %d\n",
        testReplacedVariable(),
        int(liveObjectCount()));
    // CHECK-NEXT: replaced variable: 6, live objects: 0
    printf("end: %d, live objects: %d\n", testEnd(), int(liveObjectCount()));
    // CHECK-NEXT: end: 4, live objects: 0

    // The two array objects below are pinned and never unpinned. Neither has a reference left
    // once its pointer exists, and both stay alive.
    gPinnedArray = pinNewArray(4);
    printf(
        "pinned: %d, live objects: %d\n",
        sumThrough(gPinnedArray, 4),
        int(liveObjectCount()));
    // CHECK-NEXT: pinned: 10, live objects: 1

    // The cast hides from the compiler that the pointer leads to the temporary array object,
    // whose reference is released before the call that reads through the pointer.
    gPinnedTemporary = Ptr<uint>(makeInts(5).pin() + 4);
    let value = readThroughUnsigned(gPinnedTemporary);
    printf("pinned temporary: %d, live objects: %d\n", int(value), int(liveObjectCount()));
    // CHECK-NEXT: pinned temporary: 5, live objects: 2

    // Both array objects are still pinned, and the program still has their pointers.
    printf("still pinned: %d\n", sumThroughPinnedPointers());
    // CHECK-NEXT: still pinned: 15
    return 0;
    // CHECK-NEXT: }
}
