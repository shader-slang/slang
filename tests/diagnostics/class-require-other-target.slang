//DIAGNOSTIC_TEST:SIMPLE(diag=HOST):-target host-cpp -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=HLSL):-target hlsl -stage compute -entry computeMain

// Every class requires host C++, and a `[require]` attribute on a class adds to that
// requirement rather than offering another way to satisfy it. The class below also requires
// HLSL, so no target can use it: host C++ does not provide `hlsl`, and code generation for
// HLSL reports the class, as it does for every class that reaches a shader target.

[require(hlsl)]
/*HOST:
 ^^^^^^^ see declaration of 'require'
*/
class Counter
/*HOST:
      ^^^^^^^ see definition of 'Counter'
*/
/*HLSL:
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
/*HOST:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    Counter counter = new Counter(4);
/*HOST:
    ^^^^^^^ see using of 'Counter'
*/
    outputBuffer[0] = counter.value;
}
