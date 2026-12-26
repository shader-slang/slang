//TEST:SIMPLE(filecheck=CHECK_SPIRV): -target spirv -capability abort
// glslang does not support the extension `GL_EXT_shader_abort` yet. Remove `no-downstream-validation` when it does.
//TEST:SIMPLE(filecheck=CHECK_GLSL,no-downstream-validation): -target glsl -capability abort

// An argument of `abort` reaches the message when its value is computed in a basic block other
// than the one that aborts. With a single `try`, the error is a value of the block that tests the
// result of the call, and the `catch` block aborts with it.

RWStructuredBuffer<int> outputBuffer;

// The error of `make`. The test throws `Missing`, whose value is 1, so the value that a handler
// aborts with differs from a zero-initialized argument.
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

// The format string takes 9 bytes with its terminator, which is 3 words.
// CHECK_SPIRV: %AbortMessage = OpTypeStruct %_arr_uint_int_3 %int
// CHECK_SPIRV: OpAbortKHR %AbortMessage %

// CHECK_GLSL-NOT: Tuple
// CHECK_GLSL: abortEXT("error %d", {{[A-Za-z_0-9]+}})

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
        abort("error %d", int(error));
    }
}
