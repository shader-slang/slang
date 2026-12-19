//TEST:SIMPLE(diag=CAPABILITY):-target spirv -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=CAPABILITY):-target cpp -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=CODEGEN):-target spirv -stage compute -entry computeMain -ignore-capabilities -experimental-feature
//TEST:SIMPLE(diag=HOLDER):-target spirv -stage compute -entry readHolderMain -experimental-feature

// `RuntimeArrayObject<T>` is a class, and only host C++ code can represent an object on the
// heap, so capability checking rejects an entry point of any other target that uses one. Code
// generation reports an array that capability checking lets through, as it does for every
// other class; see `class-unsupported-target.slang`. The type is declared in the
// `collections` module and has no location in this file, so code generation points at the
// first use of it.

import slang.collections;

//CAPABILITY: see definition of 'RuntimeArrayObject.init'
//CAPABILITY: 'RuntimeArrayObject' is a class; a Slang class is a reference-counted heap object, unrelated to the HLSL 'class' keyword, and is supported only on the host C++ target (cpu_host_cpp), not on GPU targets

struct Holder
/*HOLDER:
       ^^^^^^ 'class' is not supported on this target
       ^^^^^^ class 'RuntimeArrayObject<int>' is used by code generated for target
*/
{
    RuntimeArrayObject<int> array;
    int count;
}

int readCount(Holder holder)
{
    return holder.count;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CAPABILITY:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    let array = new RuntimeArrayObject<int>(4);
/*CAPABILITY:
                    ^^^^^^^^^^^^^^^^^^ see using of 'RuntimeArrayObject.init'
*/
/*CODEGEN:
        ^^^^^ 'class' is not supported on this target
        ^^^^^ class 'RuntimeArrayObject<int>' is used by code generated for target
*/
    outputBuffer[0] = array.getCount();
}

// A static global keeps the compiler from folding the read of the holder away.
static Optional<Holder> gHolder;

// This entry point refers to `Holder` and not to a member of `RuntimeArrayObject`, so it passes
// capability checking and code generation reports the array.
[numthreads(1, 1, 1)]
void readHolderMain()
{
    outputBuffer[0] = gHolder.hasValue ? readCount(gHolder.value) : 3;
}
