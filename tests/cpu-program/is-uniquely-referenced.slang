//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks `__isUniquelyReferenced` on the kinds of counted reference other than an array object:
// a class reference, an `Optional` of one, a reference in a field of an object, a reference
// whose type is a generic parameter, and a reference to a COM interface. Each case asks once
// for every leading digit of its result, which is 1 for "the only reference" and 2 for "not
// the only reference", and `main` prints the number of objects that are still alive after
// each case, which must be zero.
//
// A reference that the program does not use again can be released before the end of its
// scope, so each case reads from every reference it has created at its end.
//
// `runtime-array-object-unique.slang` covers the references to array objects, and
// `tests/diagnostics/is-uniquely-referenced-non-reference.slang` the types that are rejected.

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

int digit(bool isUnique)
{
    return isUnique ? 1 : 2;
}

class Node
{
    int value;
    __init(int v) { value = v; }
}

class Owner
{
    Node node;
    __init(int v) { node = new Node(v); }
}

[COM("5E0B7A11-93C4-4F2A-8B6D-1A2C3D4E5F60")]
interface IValue
{
    int getValue();
}

class Value : IValue
{
    int value;
    __init(int v) { value = v; }
    int getValue() { return value; }
}

[noinline]
int testClassReference()
{
    var first = new Node(1);
    int result = digit(__isUniquelyReferenced(first));
    var second = first;
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    second = new Node(2);
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    return result * 100 + first.value * 10 + second.value;
}

// An `Optional` that is `none` holds no reference, so it does not hold the only one.
[noinline]
int testOptionalReference()
{
    Optional<Node> first = none;
    int result = digit(__isUniquelyReferenced(first));
    first = new Node(3);
    result = result * 10 + digit(__isUniquelyReferenced(first));
    Optional<Node> second = first;
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    second = none;
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    return result * 10 + first.value.value;
}

[noinline]
int testField()
{
    let owner = new Owner(4);
    int result = digit(__isUniquelyReferenced(owner.node));
    let other = owner.node;
    result = result * 10 + digit(__isUniquelyReferenced(owner.node));
    return result * 10 + other.value;
}

[noinline]
bool isUnique<T>(inout T reference)
{
    return __isUniquelyReferenced(reference);
}

[noinline]
int testGenericParameter()
{
    var first = new Node(5);
    int result = digit(isUnique(first));
    Optional<Node> second = first;
    result = result * 10 + digit(isUnique(first));
    result = result * 10 + digit(isUnique(second));
    return result * 100 + first.value * 10 + second.value.value;
}

// The type of an interface-typed argument is not inferred, so a call states the interface.
[noinline]
int testComReference()
{
    IValue first = new Value(6);
    int result = digit(__isUniquelyReferenced<IValue>(first));
    IValue second = first;
    result = result * 10 + digit(__isUniquelyReferenced<IValue>(first));
    result = result * 10 + digit(__isUniquelyReferenced<IValue>(second));
    second = new Value(7);
    result = result * 10 + digit(__isUniquelyReferenced<IValue>(first));
    return result * 100 + first.getValue() * 10 + second.getValue();
}

[noinline]
Optional<IValue> makeValue(int v)
{
    IValue created = new Value(v);
    return created;
}

[noinline]
int testOptionalComReference()
{
    Optional<IValue> first = none;
    int result = digit(__isUniquelyReferenced(first));
    first = makeValue(8);
    result = result * 10 + digit(__isUniquelyReferenced(first));
    Optional<IValue> second = first;
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    return result * 100 + first.value.getValue() * 10 + second.value.getValue();
}

// A class reference and a reference to a COM interface that the class implements refer to one
// object, which has one count.
[noinline]
int testClassAndComReference()
{
    var object = new Value(9);
    int result = digit(__isUniquelyReferenced(object));
    IValue asInterface = object;
    result = result * 10 + digit(__isUniquelyReferenced(object));
    result = result * 10 + digit(__isUniquelyReferenced<IValue>(asInterface));
    return result * 100 + object.value * 10 + asInterface.getValue();
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("class reference: %d, live objects: %d\n", testClassReference(), int(liveObjectCount()));
    // CHECK-NEXT: class reference: 1221112, live objects: 0
    printf(
        "optional reference: %d, live objects: %d\n",
        testOptionalReference(),
        int(liveObjectCount()));
    // CHECK-NEXT: optional reference: 2122123, live objects: 0
    printf("field: %d, live objects: %d\n", testField(), int(liveObjectCount()));
    // CHECK-NEXT: field: 124, live objects: 0
    printf(
        "generic parameter: %d, live objects: %d\n",
        testGenericParameter(),
        int(liveObjectCount()));
    // CHECK-NEXT: generic parameter: 12255, live objects: 0
    printf("COM reference: %d, live objects: %d\n", testComReference(), int(liveObjectCount()));
    // CHECK-NEXT: COM reference: 122167, live objects: 0
    printf(
        "optional COM reference: %d, live objects: %d\n",
        testOptionalComReference(),
        int(liveObjectCount()));
    // CHECK-NEXT: optional COM reference: 212288, live objects: 0
    printf(
        "class and COM reference: %d, live objects: %d\n",
        testClassAndComReference(),
        int(liveObjectCount()));
    // CHECK-NEXT: class and COM reference: 12299, live objects: 0
    return 0;
    // CHECK-NEXT: }
}
