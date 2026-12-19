//TEST:SIMPLE(diag=DEVICE):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=KERNEL):-target cpp -entry computeMain -stage compute

// The message of a `static_assert` can be the result of a function. In device code a `String`
// is the text of a string literal, and the compiler reads the text through the result of the
// function, so the error for the failed assertion (E41400) has the message. A CPU target keeps
// the call, so the compiler does not know the text and reports the failure without a message
// (E41401).

String getMessage()
{
    return "the count is out of range";
}

StaticString getStaticMessage()
{
    return "the size is out of range";
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    static_assert(false, getMessage());
//DEVICE:        ^ static assertion failed
//DEVICE:        ^ static assertion failed, the count is out of range
//KERNEL:        ^ static assertion failed
//KERNEL:        ^ static assertion failed.
    static_assert(false, getStaticMessage());
//DEVICE:        ^ static assertion failed
//DEVICE:        ^ static assertion failed, the size is out of range
//KERNEL:        ^ static assertion failed
//KERNEL:        ^ static assertion failed.
    outputBuffer[0] = 1;
}
