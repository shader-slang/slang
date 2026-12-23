//TEST:SIMPLE(filecheck=CHAIN):-target spirv -entry computeMain -stage compute -emit-spirv-directly
//TEST:SIMPLE(filecheck=CHAIN):-target spirv -entry computeMain -stage compute -emit-spirv-directly -O0
//TEST:SIMPLE(filecheck=MERGE):-target spirv -entry merge -stage compute -emit-spirv-directly -O0
//TEST:SIMPLE(filecheck=DEVICE):-target spirv -entry physicalOptional -stage compute -emit-spirv-directly -O0
//TEST:SIMPLE(diag=LOCAL,non-exhaustive):-target spirv -entry localOptional -stage compute -emit-spirv-directly -O0

RWStructuredBuffer<int> buf;
RWStructuredBuffer<int> outp;

[noinline]
int* bar(int* p) { return p; }

[noinline]
int read(int* p) { return *p; }

// #15254. The return, the call result and the reader parameter must agree.
// CHAIN-NOT: PhysicalStorageBuffer
// CHAIN: [[PTR:%[a-zA-Z0-9_]+]] = OpTypePointer StorageBuffer %int
// CHAIN-NOT: PhysicalStorageBuffer
// CHAIN: [[X:%[a-zA-Z0-9_]+]] = OpFunctionCall [[PTR]] %bar
// CHAIN: OpFunctionCall %int %read [[X]]
// CHAIN: %bar = OpFunction [[PTR]] DontInline
// CHAIN: OpFunctionParameter [[PTR]]
// CHAIN: %read = OpFunction %int DontInline
// CHAIN: OpFunctionParameter [[PTR]]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outp[tid.x] = read(bar(&buf[tid.x]));
}

// Wait for a scalar-only helper, a nested call and an offset before merging the two writes.
// MERGE-NOT: PhysicalStorageBuffer
// MERGE: [[PTR:%[a-zA-Z0-9_]+]] = OpTypePointer StorageBuffer %int
// MERGE: [[FIRST:%[a-zA-Z0-9_]+]] = OpFunctionCall [[PTR]] %elementAt
// MERGE: [[NEXT:%[a-zA-Z0-9_]+]] = OpFunctionCall [[PTR]] %bar [[FIRST]]
// MERGE: OpPtrAccessChain [[PTR]] [[NEXT]]
// MERGE: [[X:%[a-zA-Z0-9_]+]] = OpLoad [[PTR]]
// MERGE: OpFunctionCall %int %read [[X]]
[noinline]
int* elementAt(uint i) { return &buf[i]; }

[numthreads(1, 1, 1)]
void merge(uint3 tid : SV_DispatchThreadID)
{
    int* p = bar(elementAt(tid.x)) + 1;
    if (tid.x == 0)
        p = &buf[0];
    outp[tid.x] = read(p);
}

// #12498. Here none lowers to a physical zero pointer. A physical value agrees with it.
// The result still needs to wake the caller so sum gets its two different pointer types.
// DEVICE-DAG: [[PTR:%[a-zA-Z0-9_]+]] = OpTypePointer PhysicalStorageBuffer %int
// DEVICE-DAG: [[SB:%[a-zA-Z0-9_]+]] = OpTypePointer StorageBuffer %int
// DEVICE: [[X:%[a-zA-Z0-9_]+]] = OpFunctionCall [[PTR]] %pick
// DEVICE: OpFunctionCall %int %sum [[X]]
// DEVICE: %pick = OpFunction [[PTR]]
// DEVICE: OpConvertUToPtr [[PTR]]
// DEVICE: %sum = OpFunction %int DontInline
// DEVICE: OpFunctionParameter [[PTR]]
// DEVICE: OpFunctionParameter [[SB]]
[noinline]
Optional<int*> pick(int* p, bool c)
{
    if (c)
        return p;
    return none;
}

[noinline]
int sum(int* p, int* q) { return *p + *q; }

[numthreads(1, 1, 1)]
void physicalOptional(uint3 tid : SV_DispatchThreadID, uniform int* physical)
{
    let x = pick(physical, tid.x > 0);
    outp[0] = x.hasValue ? sum(x.value, &buf[0]) : -1;
}

// A Function pointer and the physical zero cannot share a SPIR-V return type.
// LOCAL: use of pointer with inconsistent address space
[numthreads(1, 1, 1)]
void localOptional(uint3 tid : SV_DispatchThreadID)
{
    int n = int(tid.x);
    outp[0] = pick(&n, tid.x > 0).hasValue ? 1 : -1;
}
