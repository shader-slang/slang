//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry useCounter
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry useCounter
//TEST:SIMPLE(filecheck=NARROWED):-target host-cpp -stage compute -entry useEitherTarget

// Every class requires host C++, and the `[require]` attributes of a class narrow that
// requirement. `Counter` names only HLSL, which has nothing in common with host C++, so no
// target can use it. `EitherTarget` names HLSL and C++, and host C++ satisfies what is left of
// the two alternatives, so the class compiles for host C++.

[require(hlsl)]
/*CHECK:
 ^^^^^^^ see declaration of 'require'
*/
class Counter
/*CHECK:
      ^^^^^^^ see definition of 'Counter'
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
/*CHECK:
     ^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^ entrypoint 'useCounter' uses features that are not available in 'compute' stage
*/
{
    Counter counter = new Counter(4);
/*CHECK:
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
