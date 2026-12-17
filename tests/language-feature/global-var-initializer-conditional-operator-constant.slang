// A `?:` whose operands are compile-time constants still folds in the initializer of a global
// variable: the variable keeps a constant initializer, and the target code has no branch, no
// select and no function that computes the initial value.

//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir

static const bool kUseFirst = true;
static const int kLimit = 3;

// The value of a `static const` is emitted at the scope of the module, where a `?:` is a `select`
// instruction rather than a branch.
static const float kScale = kUseFirst ? 1.5 : 2.5;

// LOWER: let %[[SCALE:[A-Za-z0-9_]+]] : Float = select(%kUseFirst, 1.5 : Float, 2.5 : Float)
// LOWER: let %kScale : Float = globalConstant(%[[SCALE]])

static int gPicked = kUseFirst ? 7 : 8;
static float gWeight = kUseFirst ? kScale : 2.5;
static int gNested = kUseFirst ? (kLimit > 3 ? 1 : 2) : 5;
static int gLiteral = false ? 9 : 10;

// HLSL-DAG: static int gPicked_0 = 7{{L?}};
// HLSL-DAG: static float gWeight_0 = 1.5{{f?}};
// HLSL-DAG: static int gNested_0 = 2{{L?}};
// HLSL-DAG: static int gLiteral_0 = 10{{L?}};
// HLSL-NOT: _init(

// SPIRV-NOT: OpBranchConditional
// SPIRV-NOT: OpSelect

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // The initial values 7, 1.5, 2 and 10 add up to 20.5.
    // SPIRV: OpStore %{{[A-Za-z0-9_]+}} %float_20_5
    outputBuffer[0] = float(gPicked) + gWeight + float(gNested) + float(gLiteral);
}
