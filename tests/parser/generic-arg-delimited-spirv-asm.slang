//TEST:SIMPLE:

// This test places a `spirv_asm` expression in the second arm of a conditional generic
// argument. The parser reads the `>` comparison inside `__convertTexel` before the
// outer conditional folds to the constant `1`.

// A generic type for checking that the conditional is accepted as an integer argument.
struct Number<int N> {}

uniform RWTexture2D<float> image;
uniform int2 coord;

static Number<true ? 1 : spirv_asm
{
    OpImageWrite $image $coord __convertTexel(2 > 1 ? 1.0 : 0.0);
    result: $$int = OpConstant 1;
}> value;
