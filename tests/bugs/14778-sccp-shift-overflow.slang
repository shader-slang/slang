// Regression test for https://github.com/shader-slang/slang/issues/14778
//
// SCCP used to fold a shift whose count is negative or at least the operand
// width to values it picked itself (0, or -1/0 for signed right shift) and
// reported nothing, while the front end treats the same shifts as
// target-defined (warning E30005, refuse to fold) so the target compiler
// decides the value. Because SCCP runs during IR lowering, before any target
// is chosen, its made-up constants reached every target. SCCP now folds
// shifts through MathIntOps and declines to fold a target-defined result, so
// these shifts survive as live instructions in the emitted code.

//TEST:SIMPLE(filecheck=CHECK_HLSL):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CHECK_SPIRV):-target spirv-asm -entry computeMain -stage compute

RWStructuredBuffer<int64_t> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    uint64_t x = 0x8000000000000000ull;
    int y = -8;
    int one = 1;
    int minusOne = -1;
    outputBuffer[0] = x >> 64;        // count == width
    outputBuffer[1] = y >> 40;        // count > width, negative value
    outputBuffer[2] = one << 32;      // count == width
    outputBuffer[3] = one << minusOne; // negative count
}

// The shifts must reach the target unfolded instead of folding to 0 / -1.
// The E41030 literal-shift warning still fires with its historical wording,
// which no longer matches the target-defined semantics; pinning it keeps that
// inconsistency visible instead of silent.
//CHECK_HLSL: result will be always zero
//CHECK_HLSL: >> 64
//CHECK_HLSL: >> 40
//CHECK_HLSL: << 32
//CHECK_HLSL: << -1
//CHECK_SPIRV: OpShiftRightLogical
//CHECK_SPIRV: OpShiftRightArithmetic
//CHECK_SPIRV: OpShiftLeftLogical
//CHECK_SPIRV: OpShiftLeftLogical

// In-range shifts still fold through the shared MathIntOps path. The emitted
// constants pin that wiring, so a broken lsh/rsh dispatch cannot hide behind
// the decline lanes above.
//TEST:SIMPLE(filecheck=CHECK_FOLD):-target hlsl -entry foldMain -stage compute

struct LshTest<let V : int, let S : int>
{
    static int compute() { return V << S; }
};

struct UnsignedRshTest<let V : uint, let S : uint>
{
    static uint compute() { return V >> S; }
};

[numthreads(1, 1, 1)]
void foldMain()
{
    outputBuffer[1] = LshTest<3, 2>.compute();          // 3 << 2 => 12
    outputBuffer[2] = LshTest<-1, 1>.compute();        // -1 << 1 => -2
    outputBuffer[3] = UnsignedRshTest<0xF, 1>.compute(); // 0xF >> 1 => 7
}

//CHECK_FOLD: 7U
//CHECK_FOLD: -2L
//CHECK_FOLD: 12L

// The front end already refuses to fold this shift (it warns E30005), but
// SCCP used to fold the lowered ConstexprShr to 0 anyway. After the fix the
// shift survives to the emitted code on this path too.
//TEST:SIMPLE(filecheck=CHECK_FE):-target hlsl -entry frontEndConstMain -stage compute

static const uint64_t kTargetDefinedShift = 0x8000000000000000ull >> 64;

[numthreads(1, 1, 1)]
void frontEndConstMain()
{
    outputBuffer[0] = kTargetDefinedShift;
}

//CHECK_FE: E30005
//CHECK_FE: >> 64L

// Oversized shifts in generic value parameters: the front end cannot fold
// these, so only SCCP sees them. The results are target-defined, so the
// regression coverage asserts the shifts stay live instead.
//TEST:SIMPLE(filecheck=CHECK_RSH):-target hlsl -entry rshOverflowMain -stage compute

struct RshTest<let V : int, let S : int>
{
    static int compute() { return V >> S; }
};

struct UnsignedLshTest<let V : uint, let S : uint>
{
    static uint compute() { return V << S; }
};

[numthreads(1, 1, 1)]
void rshOverflowMain()
{
    outputBuffer[1] = RshTest<-1, 32>.compute(); // negative value >> bitWidth
    outputBuffer[2] = RshTest<-1, 33>.compute(); // negative value >> bitWidth + 1
    outputBuffer[3] = RshTest<1, 32>.compute();  // positive value >> bitWidth
    outputBuffer[4] = UnsignedLshTest<3, 32>.compute(); // unsigned value << bitWidth
}

//CHECK_RSH: 3U << 32
//CHECK_RSH: 1L >> 32
//CHECK_RSH: -1L >> 33
//CHECK_RSH: -1L >> 32
