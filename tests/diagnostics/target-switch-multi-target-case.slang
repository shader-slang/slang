//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain

// `cpp` names the two targets `cpu_kernel_cpp` and `cpu_host_cpp`, and a `case cpp:` arm of a
// `__target_switch` applies to both of them.

// A function that requires `hlsl` cannot reach either target, so the arm is reported, once.
[require(hlsl)]
int unreachableCase()
/*CHECK:
    ^^^^^^^^^^^^^^^ see definition of 'unreachableCase'
*/
{
    __target_switch
    {
    case cpp:
//CHECK: ^^^ conflicting capability requirement
//CHECK: ^^^ cpu_kernel_cpp ||
        return 1;
    case hlsl:
        return 2;
    }
}

// The first `case cpp:` arm covers both targets and leaves none for the second arm. The body
// of the second arm is still checked.
int shadowedCase()
{
    __target_switch
    {
    case cpp:
        return 1;
    case cpp:
        return undefinedFunction();
//CHECK:       ^^^^^^^^^^^^^^^^^ undefined identifier
//CHECK:       ^^^^^^^^^^^^^^^^^ undefined identifier 'undefinedFunction'.
    default:
        return 0;
    }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = unreachableCase() + shadowedCase();
}
