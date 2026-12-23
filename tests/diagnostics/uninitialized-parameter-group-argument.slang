// Direct SPIR-V diagnoses undefined parameter groups that survive as call arguments.
// Unused and replaced fields must still compile.

//TEST:SIMPLE(diag=STRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=STRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(diag=STRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016 -minimum-slang-optimization
//TEST:SIMPLE(diag=STRUCT): -target spirv -entry viaHelper -stage compute -validate-ir -Wno-41016 -minimum-slang-optimization
//TEST:SIMPLE(diag=PLAIN): -target spirv -entry plain -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=CBSTRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER
//TEST:SIMPLE(diag=CBSTRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER -O0
//TEST:SIMPLE(diag=CBSTRUCT): -target spirv -entry aggregate -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER -minimum-slang-optimization
//TEST:SIMPLE(diag=CBSTRUCT): -target spirv -entry viaHelper -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER -minimum-slang-optimization
//TEST:SIMPLE(diag=CBPLAIN): -target spirv -entry plain -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry dead -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry dead -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry deadAfterDiscard -stage fragment -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry deadAfterDiscard -stage fragment -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry unusedField -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry unusedField -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry replaced -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(diag=OK,exit-code=0): -target spirv -entry replaced -stage compute -validate-ir -Wno-41016 -DUSE_CONSTANT_BUFFER

// Both buffer types hold the same payload so only the kind of parameter group varies.
struct Scale
{
    float4 value;
};

#ifdef USE_CONSTANT_BUFFER
typealias Group = ConstantBuffer<Scale>;
#else
typealias Group = ParameterBlock<Scale>;
#endif

// Resource splitting lets a callee use weight without reading the buffer.
struct Args
{
    Group block;
    float4 weight;
};

Group bound;
RWStructuredBuffer<float4> output;
cbuffer Settings { uint useArgs; };

// readArgs and readPlain read the buffer only when useArgs != 0. Otherwise both
// return 7, so replacing the whole call with an undefined value would lose that result.
[noinline]
float4 readArgs(Args args)
{
    if (useArgs != 0)
        return args.block.value;
//STRUCT:                 ^^^^^ E56003
//STRUCT:                 ^^^^^ use of uninitialized opaque handle 'ParameterBlock<Scale_std140>'
//CBSTRUCT:               ^^^^^ E56003
//CBSTRUCT:               ^^^^^ use of uninitialized opaque handle 'cbuffer<Scale_std140>'
    return float4(7);
}

[noinline]
float4 readPlain(Group block)
{
    if (useArgs != 0)
        return block.value;
    return float4(7);
}

[numthreads(1, 1, 1)]
void aggregate()
{
    Args args;
    output[0] = readArgs(args);
}

// Add the result of readArgs on an uninitialized struct to dst.
// Address-space specialization clones this helper after the buffer type is lowered.
[noinline]
void accumulate(inout float4 dst)
{
    Args args;
    dst += readArgs(args);
}

[numthreads(1, 1, 1)]
void viaHelper()
{
    float4 result = 0;
    accumulate(result);
    output[0] = result;
}

[numthreads(1, 1, 1)]
void plain()
{
    Group block;
    output[0] = readPlain(block);
//PLAIN:                 ^ E56003
//PLAIN:                 ^ use of uninitialized opaque handle 'ParameterBlock<Scale_std140>'
//CBPLAIN:               ^ E56003
//CBPLAIN:               ^ use of uninitialized opaque handle 'cbuffer<Scale_std140>'
}

[numthreads(1, 1, 1)]
void dead()
{
    Args args;
    readArgs(args);
    output[0] = 1;
}

// When discard lowers to OpKill, the following call is unreachable and needs no diagnostic.
float4 deadAfterDiscard() : SV_Target
{
    Args args;
    discard;
    return readArgs(args);
}

[noinline]
float4 readWeight(Args args)
{
    return args.weight;
}

[numthreads(1, 1, 1)]
void unusedField()
{
    Args args;
    output[0] = readWeight(args);
}

[noinline]
float4 replaceThenRead(Args args)
{
    args.block = bound;
    return args.block.value;
}

[numthreads(1, 1, 1)]
void replaced()
{
    Args args;
    output[0] = replaceThenRead(args);
}
