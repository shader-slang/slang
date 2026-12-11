//TEST:SIMPLE(filecheck=CHECK): -std 202c -target hlsl -entry main -stage compute -validate-ir

// Intrinsic assembly accepts type operands. An alias and a direct `dyn` expression both
// name the box type. The template also emits a value operand.
[anyValueSize(16)]
interface IFoo {}
typealias Box = dyn IFoo;

int evaluateAssembly(int value)
{
    __intrinsic_asm "(7315 + $0)", value, Box, dyn IFoo;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void main()
{
    outputBuffer[0] = evaluateAssembly(7);
}

// CHECK: 7315 + (7
