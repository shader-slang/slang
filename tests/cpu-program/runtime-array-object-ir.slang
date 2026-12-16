//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir -experimental-feature
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease -experimental-feature
//TEST:SIMPLE(filecheck=IR_INT):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease -experimental-feature
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(filecheck=CPP_DESTROY):-target host-cpp -stage compute -entry computeMain -experimental-feature

// Checks the instructions that the compiler generates for `RuntimeArrayObject<T>`: what lowering
// emits for its members, the destroy function that the ownership pass generates for each element
// type and names in the allocation, and that the folding pass keeps a retain in front of an
// `isUniquelyReferenced`. `runtime-array-object.slang` and `runtime-array-object-unique.slang`
// check that the counts balance when the code runs.

import slang.collections;

class Node
{
    int value;
    __init(int v) { value = v; }
}

// Lowering emits one instruction for each member of `RuntimeArrayObject`, and the allocation
// has only the element count.
//
// LOWER-LABEL: nameHint("makeNodes")
// LOWER: allocRuntimeArrayObject(%count)
// LOWER: getRuntimeArrayObjectElementPtr(
// LOWER: getRuntimeArrayObjectCount(
//
// The ownership pass names the destroy function of the array in the allocation.
//
// IR-LABEL: nameHint("makeNodes")
// IR: RuntimeArrayObject(ClassRef(%Node)){{.*}}= allocRuntimeArrayObject(%count, %[[DESTROY:[0-9a-zA-Z_]+]])
//
// CPP-LABEL: makeNodes_0(
// CPP: slang_allocRuntimeArrayObject<Node_0*, &_destroyRuntimeArrayObject_{{[0-9]+}}>(
[noinline]
RuntimeArrayObject<Node> makeNodes(int count)
{
    let array = new RuntimeArrayObject<Node>(count);
    array[0] = new Node(array.getCount());
    return array;
}

// A value that is read before `isUniquelyReferenced` and used after it keeps its reference
// across the instruction, because the instruction reads the count.
//
// IR-LABEL: nameHint("readAroundTest")
// IR: [[SAVED:%[0-9a-zA-Z_]+]]{{.*}}= load(
// IR-NEXT: retain([[SAVED]])
// IR: isUniquelyReferenced(
// IR: release([[SAVED]])
//
// CPP-LABEL: readAroundTest_0(
// CPP: slang_retainObject(
// CPP: slang_isUniquelyReferenced(
// CPP: slang_releaseRuntimeArrayObject(
[noinline]
int readAroundTest(inout RuntimeArrayObject<int> array)
{
    let saved = array;
    int result = 0;
    if (__isUniquelyReferenced(array))
        result = 1;
    return result + saved.getCount();
}

// A read through an array that a variable holds needs no counting. The instructions that read
// the count and an element change no reference count, so the folding pass removes the retain of
// the loaded reference together with its release.
//
// IR-LABEL: nameHint("readElement")
// IR-NOT: retain(
// IR-NOT: release(
// IR: return_val(
[noinline]
int readElement(inout RuntimeArrayObject<int> array, int index)
{
    return array[index] + array.getCount();
}

// Allocating an array has no effect that the program can observe, so an array that is never
// used is not allocated.
//
// IR-LABEL: nameHint("unusedArray")
// IR-NOT: allocRuntimeArrayObject(
// IR: return_val(
[noinline]
void unusedArray(int count)
{
    let unused = new RuntimeArrayObject<int>(count);
    printf("%d\n", count);
}

[noinline]
RuntimeArrayObject<int> makeInts(int count)
{
    return new RuntimeArrayObject<int>(count);
}

[noinline]
void writeThrough(inout int value)
{
    value = 3;
}

// An element that is passed to an `inout` parameter is passed as its address, which is an
// address inside the array. An array that only the address keeps in use is therefore released
// after the last use of the address.
//
// IR-LABEL: nameHint("elementOfTemporary")
// IR: [[ARRAY:%[0-9a-zA-Z_]+]]{{.*}}= call %makeInts(
// IR: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}= getRuntimeArrayObjectElementPtr([[ARRAY]],
// IR: call %writeThrough([[ELEMENT]])
// IR: release([[ARRAY]])
[noinline]
void elementOfTemporary()
{
    writeThrough(makeInts(2)[0]);
}

void computeMain()
{
    var nodes = makeNodes(2);
    var ints = new RuntimeArrayObject<int>(1);
    int result = readAroundTest(ints) + readElement(ints, 0) + nodes[0].value;
    unusedArray(3);
    elementOfTemporary();
}

// The destroy function of an array whose elements hold references releases every element and
// then frees the array.
//
// IR: func %[[DESTROY]]
// IR: getRuntimeArrayObjectCount(
// IR: getRuntimeArrayObjectElementPtr(
// IR-NEXT: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}= load(
// IR-NEXT: release([[ELEMENT]])
// IR: freeObject(
//
// The one of an array of `int` only frees the array.
//
// IR_INT: func %{{.*}}: Func(Void, RuntimeArrayObject(Int))
// IR_INT-NEXT: {
// IR_INT-NEXT: block
// IR_INT-NEXT: param
// IR_INT-NEXT: freeObject(
// IR_INT-NEXT: return_val(
//
// The C++ code of a destroy function frees the array with the function of the prelude.
//
// CPP_DESTROY: _destroyRuntimeArrayObject_{{[0-9]+}}(
// CPP_DESTROY: slang_freeRuntimeArrayObject(
