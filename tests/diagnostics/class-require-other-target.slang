//DIAGNOSTIC_TEST:SIMPLE(diag=HOST):-target host-cpp -stage compute -entry useCounter
//DIAGNOSTIC_TEST:SIMPLE(diag=HLSL):-target hlsl -stage compute -entry useCounter
//TEST:SIMPLE(filecheck=NARROWED):-target host-cpp -stage compute -entry useEitherTarget

// Every class requires host C++, and the `[require]` attributes of a class narrow that
// requirement. `Counter` names only HLSL, which has nothing in common with host C++, so no
// target can use it. `EitherTarget` names HLSL and C++, and host C++ satisfies what is left of
// the two alternatives, so the class compiles for host C++. On HLSL, the class requirement
// itself rules out the target, so the error also explains what a Slang class is.

[require(hlsl)]
/*HOST:
 ^^^^^^^ see declaration of 'require'
*/
/*HLSL:
 ^^^^^^^ see declaration of 'require'
*/
class Counter
/*HOST:
      ^^^^^^^ see definition of 'Counter'
*/
/*HLSL:
      ^^^^^^^ see definition of 'Counter'
      ^^^^^^^ 'Counter' is a class; a Slang class is a reference-counted heap object, unrelated to the HLSL 'class' keyword, and is supported only on the host C++ target (cpu_host_cpp), not on GPU targets
*/
{
    int value;
    __init(int start) { value = start; }
}

[require(hlsl)]
[require(cpp)]
class EitherTarget
{
    int value;
    __init(int start) { value = start; }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void useCounter()
/*HOST:
     ^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^ entrypoint 'useCounter' uses features that are not available in 'compute' stage
*/
/*HLSL:
     ^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^ entrypoint 'useCounter' uses features that are not available in 'compute' stage
*/
{
    Counter counter = new Counter(4);
/*HOST:
    ^^^^^^^ see using of 'Counter'
*/
/*HLSL:
    ^^^^^^^ see using of 'Counter'
*/
    outputBuffer[0] = counter.value;
}

[numthreads(1, 1, 1)]
void useEitherTarget()
{
    // NARROWED: slang_allocObject<EitherTarget_0>
    EitherTarget either = new EitherTarget(3);
    outputBuffer[0] = either.value;
}
