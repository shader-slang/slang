//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target spirv -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target glsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target hlsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target metal -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target wgsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target cuda -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CAPABILITY):-target cpp -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CODEGEN):-target spirv -stage compute -entry computeMain -ignore-capabilities
//DIAGNOSTIC_TEST:SIMPLE(diag=CODEGEN):-target cpp -stage compute -entry computeMain -ignore-capabilities
//DIAGNOSTIC_TEST:SIMPLE(diag=CODEGEN):-target spirv -stage compute -entry readHolderMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CODEGEN):-target spirv -stage compute -entry unusedHolderMain

// An instance of a class lives on a heap and is reference counted, which only host C++ code
// can represent, so every class requires the capability `cpu_host_cpp`. A shader target
// cannot provide that capability, and capability checking rejects an entry point that uses
// a class and points at the use. `-target cpp` generates C++ for a shader kernel, whose
// prelude has no object support; its target is `cpu_kernel_cpp`, so capability checking
// rejects the class there too.
//
// Code generation reports a class that capability checking lets through, instead of emitting
// code that the target cannot compile. `-ignore-capabilities` turns capability checking off.

class Counter
/*CAPABILITY:
      ^^^^^^^ see definition of 'Counter'
      ^^^^^^^ 'Counter' is a class; a Slang class is a reference-counted heap object, unrelated to the HLSL 'class' keyword, and is supported only on the host C++ target (cpu_host_cpp), not on GPU targets
*/
/*CODEGEN:
      ^^^^^^^ 'class' is not supported on this target
      ^^^^^^^ class 'Counter' is used by code generated for target
*/
{
    int value;
    __init(int start) { value = start; }
}

struct Holder
{
    Counter counter;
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
    Counter counter = new Counter(4);
/*CAPABILITY:
    ^^^^^^^ see using of 'Counter'
*/
    outputBuffer[0] = counter.value;
}

// A variable of type `Holder` needs an initializer, which would have to refer to `Counter`.
// An optional `Holder` starts out as `none` instead, and a static global keeps the compiler
// from folding the read of it away.
static Optional<Holder> gHolder;

// Capability checking follows the declarations that code refers to. This entry point refers
// to `Holder`, and to neither `Counter` nor the field of that type, so it passes capability
// checking and code generation reports the class.
[numthreads(1, 1, 1)]
void readHolderMain()
{
    outputBuffer[0] = gHolder.hasValue ? readCount(gHolder.value) : 3;
}

// A local variable keeps the references that it holds until its scope ends, whether or not
// the code reads the variable, so an entry point that only declares such a variable uses the
// class as well.
[numthreads(1, 1, 1)]
void unusedHolderMain()
{
    Optional<Holder> holder = none;
    outputBuffer[0] = 1;
}
