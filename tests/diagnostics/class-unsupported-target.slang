//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target glsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target metal -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target wgsl -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target cuda -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target cpp -stage compute -entry computeMain

// An instance of a class lives on a heap and is reference counted, which only host C++ code
// can represent. Every other target reports the class that the generated code still uses,
// instead of emitting code that the target cannot compile. `-target cpp` generates C++ for a
// shader kernel, whose prelude has no object support, so it is one of those targets.

class Counter
/*CHECK:
      ^^^^^^^ 'class' is not supported on this target
      ^^^^^^^ class 'Counter' is used by code generated for target
*/
{
    int value;
    __init(int start) { value = start; }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Counter counter = new Counter(4);
    outputBuffer[0] = counter.value;
}
