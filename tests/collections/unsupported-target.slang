//TEST:SIMPLE(diag=CAPABILITY):-target spirv -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=HOLDER):-target spirv -stage compute -entry readHolderMain -experimental-feature

// A list keeps its elements in an array on the heap, which only host C++ code has, so the list
// type requires the capability `cpu_host_cpp`. Capability checking rejects an entry point of
// any other target that declares a list, also when it calls no operation that uses the array.
// Code generation reports a list that capability checking lets through, because the program
// only holds it in a field that no code names. The array type is declared in the core module
// and the list in a precompiled module, so neither has a location, and code generation points
// at the nearest use in this file.

import slang.collections;

//CAPABILITY: see definition of 'ArrayList.init'

RWStructuredBuffer<int> outputBuffer;

struct Holder
/*HOLDER:
       ^^^^^^ 'class' is not supported on this target
       ^^^^^^ class 'RuntimeArrayObject<int>' is used by code generated for target
*/
{
    ArrayList<int> list;
    int id;
}

int readId(Holder holder)
{
    return holder.id;
}

[numthreads(1, 1, 1)]
void computeMain()
/*CAPABILITY:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    ArrayList<int> list;
/*CAPABILITY:
                   ^^^^ see using of 'ArrayList.init'
*/
    outputBuffer[0] = list.getCount();
}

// A static global keeps the compiler from folding the read of the holder away.
static Optional<Holder> gHolder;

// This entry point names no list, so it passes capability checking.
[numthreads(1, 1, 1)]
void readHolderMain()
{
    outputBuffer[0] = gHolder.hasValue ? readId(gHolder.value) : 3;
}
