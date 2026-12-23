//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute -O0 -capability SPV_KHR_variable_pointers
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute -O0
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK):-output-using-type

// `increment` is `noinline` and takes an `inout int`, so each call passes the address of its
// argument. The three call sites pass derived pointers: a field of a local struct and an element
// of a local array (Function storage), and a field of a `static` global struct (Private storage).
// SPIR-V requires the pointer operand of `OpFunctionCall` to be a memory object declaration; an
// access chain result is only allowed there for StorageBuffer and Workgroup pointers, and only
// when variable pointers are enabled. Function and Private derived pointers are therefore copied
// into a function-local temporary variable before the call and written back after, whether or not
// the target enables `SPV_KHR_variable_pointers`.
//
// A failure of this test means the compiler passed an access chain result directly as a call
// operand, which `spirv-val` rejects with "Pointer operand must be a memory object declaration".
// The SPIRV legs compile at -O0 because spirv-opt only runs at non-zero optimization levels and
// can rewrite the temporary-copy shape the checks assert; -O0 pins Slang's raw emission.

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

struct Pair
{
    int a;
    int b;
};

static Pair gPair;

[noinline]
void increment(inout int x, int delta)
{
    x += delta;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Pair localPair = { int(tid.x) + 1, 10 };
    int localArr[2] = { 20, 30 };
    gPair = { 40, 50 };

    increment(localPair.b, 5);
    increment(localArr[1], 7);
    increment(gPair.b, 9);

    outputBuffer[0] = localPair.b;
    outputBuffer[1] = localArr[1];
    outputBuffer[2] = gPair.b;
}

// Each call operand is a function-local temporary `OpVariable`, not the `OpAccessChain` result.
// SPIRV: %[[T0:[0-9A-Za-z_]+]] = OpVariable %_ptr_Function_int Function
// SPIRV: %[[T1:[0-9A-Za-z_]+]] = OpVariable %_ptr_Function_int Function
// SPIRV: %[[T2:[0-9A-Za-z_]+]] = OpVariable %_ptr_Function_int Function
// SPIRV: OpFunctionCall %void %increment %[[T0]] %int_5
// SPIRV: OpFunctionCall %void %increment %[[T1]] %int_7
// SPIRV: OpFunctionCall %void %increment %[[T2]] %int_9

// CHECK: 15
// CHECK: 37
// CHECK: 59
