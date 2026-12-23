// The CUDA prelude's `intptr_t`/`uintptr_t` are the same types as `int64_t`/`uint64_t`, as in
// CCCL's `<cuda/std/cstdint>` (`using intptr_t = int64_t;`). If the prelude declared them as
// `ptrdiff_t`/`size_t` instead, they would be `long`/`unsigned long` on LP64 Linux while
// `int64_t` is `long long`, and NVRTC would reject any kernel that includes a CCCL header
// (for example through `<cooperative_groups.h>`) with "invalid redeclaration of type name
// "intptr_t"". On Windows `ptrdiff_t` is `long long` already, so this test can only fail on a
// platform where `ptrdiff_t` is `long`, such as Linux.

//TEST:SIMPLE(filecheck=PTX): -target ptx -entry computeMain -stage compute

// PTX: .entry computeMain

RWStructuredBuffer<uint> outputBuffer;

// Fails to compile unless intptr_t is int64_t and uintptr_t is uint64_t.
uint intptrIsInt64()
{
    __target_switch
    {
    case cuda:
        __requirePrelude(R"(
template<typename A, typename B> struct SlangTestIsSame { static const bool value = false; };
template<typename A> struct SlangTestIsSame<A, A> { static const bool value = true; };
static_assert(SlangTestIsSame<intptr_t, int64_t>::value, "intptr_t must be int64_t, as in CCCL");
static_assert(SlangTestIsSame<uintptr_t, uint64_t>::value, "uintptr_t must be uint64_t, as in CCCL");
)");
        __intrinsic_asm "(1u)";
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = intptrIsInt64();
}
