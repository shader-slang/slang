//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target metal -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target wgsl -stage compute -entry computeMain

// https://github.com/shader-slang/slang/issues/12485
// The single-argument `new` passes the front end on a shader target, where it used to abort
// with an internal error. Code generation then reports that the target cannot represent the
// class instance, which is the only diagnostic. `tests/cpu-program/class-new-single-arg.slang`
// runs the same construction on a target that supports classes.

class Counter
/*CHECK:
      ^^^^^^^ 'class' is not supported on this target
      ^^^^^^^ class 'Counter' is used by code generated for target
*/
{
    int v;
    __init(int start) { v = start * 2; }
    int get() { return v; }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Counter c = new Counter(4 + int(tid.x));
    outputBuffer[0] = c.get();
}
