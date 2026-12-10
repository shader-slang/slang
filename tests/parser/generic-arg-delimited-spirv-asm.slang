//TEST:SIMPLE:

struct Number<int N> {}

uniform RWTexture2D<float> image;
uniform int2 coord;

// The conditional folds to `1` after parsing the comparison in `__convertTexel`.
static Number<true ? 1 : spirv_asm
{
    OpImageWrite $image $coord __convertTexel(2 > 1 ? 1.0 : 0.0);
    result: $$int = OpConstant 1;
}> value;
