//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute

// An argument of `printf` reaches the generated code when its value is computed in a basic block
// other than the one that prints it. With a single `try`, the error is a value of the block that
// tests the result of the call, and the `catch` block prints it. The arguments are operands of
// the `printf` itself, so the generated code never holds them in a tuple.

RWStructuredBuffer<int> outputBuffer;

// The error of `make`. The test throws `Missing`, whose value is 1, so the value that a handler
// prints differs from a zero-initialized argument.
enum MakeError
{
    Negative,
    Missing,
}

// Return `value`, or throw `MakeError.Missing` when `value` is negative.
int make(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return value;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    do
    {
        let made = try make(int(tid.x) - 1);
        outputBuffer[0] = made;
    }
    catch (error: MakeError)
    {
        // HLSL-NOT: Tuple
        // HLSL: printf("error %d", {{[A-Za-z_0-9]+}});

        // GLSL-NOT: Tuple
        // GLSL: debugPrintfEXT("error %d", {{[A-Za-z_0-9]+}});

        // SPIRV: OpExtInst %void %{{[0-9]+}} DebugPrintf %{{[A-Za-z_0-9]+}} %{{[A-Za-z_0-9]+}}

        // METAL-NOT: Tuple
        // METAL: os_log_default.log("error %d", {{[A-Za-z_0-9]+}});
        printf("error %d", int(error));
    }
}
