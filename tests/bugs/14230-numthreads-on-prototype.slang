//TEST:SIMPLE(filecheck=CHECK): -target spirv

// A prototype and its definition lower to two IR functions with the same
// mangled name. The linker keeps the definition as the "best" candidate, but
// attributes that only the prototype carries (`[numthreads]` here) must still
// reach the linked function, so the generated code agrees with reflection.

RWStructuredBuffer<uint> b;

[shader("compute")]
[numthreads(4, 1, 1)]
void F(uint3 t : SV_DispatchThreadID);

void F(uint3 t : SV_DispatchThreadID)
{
    b[t.x] = t.x;
}

// When both declarations carry `[numthreads]`, the definition's value wins in the generated
// code. Reflection still reports the prototype's value for G: it reads the `[numthreads]`
// attribute off the entry-point declaration's AST node, so when a redeclaration family
// disagrees, reflection and codegen report different values.
[shader("compute")]
[numthreads(8, 1, 1)]
void G(uint3 t : SV_DispatchThreadID);

[numthreads(2, 1, 1)]
void G(uint3 t : SV_DispatchThreadID)
{
    b[t.x] = t.x;
}

// CHECK: OpEntryPoint GLCompute %F "F"
// CHECK: OpEntryPoint GLCompute %G "G"
// CHECK: OpExecutionMode %F LocalSize 4 1 1
// CHECK: OpExecutionMode %G LocalSize 2 1 1
