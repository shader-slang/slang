//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target metal -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target wgsl -stage compute -entry computeMain

// https://github.com/shader-slang/slang/issues/12485
// The single-argument `new` passes overload resolution on a shader target, where it used to
// abort with an internal error. Capability checking then reports that the entry point uses a
// class, which a shader target cannot represent, and that error is the only one.
// `tests/cpu-program/class-new-single-arg.slang` runs the same construction on a target that
// supports classes.

class Counter
/*CHECK:
      ^^^^^^^ see definition of 'Counter'
      ^^^^^^^ 'Counter' is a class; a Slang class is a reference-counted heap object, unrelated to the HLSL 'class' keyword, and is supported only on the host C++ target (cpu_host_cpp), not on GPU targets
*/
{
    int v;
    __init(int start) { v = start * 2; }
    int get() { return v; }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
/*CHECK:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    Counter c = new Counter(4 + int(tid.x));
/*CHECK:
    ^^^^^^^ see using of 'Counter'
*/
    outputBuffer[0] = c.get();
}
