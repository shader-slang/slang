// Direct SPIR-V cannot index an undefined array of constant buffers. Diagnose the
// array only if it survives dead-code elimination, so an unused field is harmless.

//TEST:SIMPLE(diag=FIELD): -target spirv -entry readField -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=FIELD): -target spirv -entry readField -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(diag=GUARD): -target spirv -entry readGuarded -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(diag=PLAIN): -target spirv -entry readLocal -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=CONSTANT): -target spirv -entry readFirst -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=NESTED): -target spirv -entry readNested -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry unusedField -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry readBound -stage compute -validate-ir -Wno-41016

struct Scale
{
    float4 value;
};

struct Args
{
    ConstantBuffer<Scale> blocks[2];
    float4 weight;
};

cbuffer Settings { uint index; uint useArgs; };
ConstantBuffer<Scale> bound[2];
RWStructuredBuffer<float4> output;

// A dynamic index requires a temporary array of Uniform pointers in function storage.
[numthreads(1, 1, 1)]
void readField()
{
    Args args;
    output[0] = args.blocks[index & 1].value;
//FIELD:                   ^ E56003
//FIELD:                   ^ use of uninitialized opaque handle 'array<cbuffer<Scale_std140>,2>'
}

// The read is still reachable when the condition depends on a uniform.
[numthreads(1, 1, 1)]
void readGuarded()
{
    Args args;
    float4 result = float4(7);
    if (useArgs != 0)
        result = args.blocks[index & 1].value;
//GUARD:                    ^ E56003
//GUARD:                    ^ use of uninitialized opaque handle 'array<cbuffer<Scale_std140>,2>'
    output[0] = result;
}

[numthreads(1, 1, 1)]
void readLocal()
{
    ConstantBuffer<Scale> blocks[2];
    output[0] = blocks[index & 1].value;
//PLAIN:              ^ E56003
//PLAIN:              ^ use of uninitialized opaque handle 'array<cbuffer<Scale_std140>,2>'
}

// A constant index extracts the pointer directly, without creating a temporary.
[numthreads(1, 1, 1)]
void readFirst()
{
    Args args;
    output[0] = args.blocks[0].value;
//CONSTANT:                ^ E56003
//CONSTANT:                ^ use of uninitialized opaque handle 'array<cbuffer<Scale_std140>,2>'
}

[numthreads(1, 1, 1)]
void readNested()
{
    ConstantBuffer<Scale> blocks[2][3];
    output[0] = blocks[index & 1][0].value;
//NESTED:             ^ E56003
//NESTED:             ^ use of uninitialized opaque handle 'array<array<cbuffer<Scale_std140>,3>,2>'
}

[numthreads(1, 1, 1)]
void unusedField()
{
    Args args;
    output[0] = args.weight;
}

[numthreads(1, 1, 1)]
void readBound()
{
    output[0] = bound[index & 1].value;
}
