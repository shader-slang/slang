//TEST:INTERPRET(hgvm,filecheck=OUT): -api default
//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// Host matrix products and `transpose`, the math functions that the core module builds for HGBC
// from other instructions (`atan`, `acos`, `round`, `trunc`, `fmod`, `step`, `smoothstep`,
// `countbits`), and `select`, `&&`, and `||` on vectors, which have HGBC instructions of their own.
// Inputs come from [noinline] parameters so the interpreter executes the bytecode instead of the
// compiler folding constants.

void check(bool condition, String message)
{
    if (!condition)
        hgbc_asm { OpFail $message; };
}

struct Sample
{
    float3 position;
    uint id;
}

class Tally
{
    uint count;

    [host]
    __init(uint initialCount)
    {
        count = initialCount;
    }
}

/// Reports whether `value` is within a few units in the last place of `expected`.
bool isNear(float value, float expected)
{
    return abs(value - expected) <= 5e-7 * abs(expected);
}

[noinline]
void checkProducts(float3x3 m, float3 v, float2x2 a, float2x2 b, float2x3 wide, int2x2 im, float s)
{
    check(mul(v, float3(4.0, 5.0, 6.0)) == 32.0, "vector times vector");
    check(mul(im[1], int2(5, -6)) == -9, "integer vector times vector");

    float3 mv = mul(m, v);
    check(mv.x == 14.0 && mv.y == 32.0 && mv.z == 50.0, "matrix times vector");
    float3 vm = mul(v, m);
    check(vm.x == 30.0 && vm.y == 36.0 && vm.z == 42.0, "vector times matrix");
    float2x2 ab = mul(a, b);
    check(
        ab[0][0] == 19.0 && ab[0][1] == 22.0 && ab[1][0] == 43.0 && ab[1][1] == 50.0,
        "matrix times matrix");

    int2 imv = mul(im, int2(1, 2));
    check(imv.x == 5 && imv.y == 11, "integer matrix times vector");
    int2x2 imm = mul(im, im);
    check(imm[0][0] == 7 && imm[0][1] == 10 && imm[1][0] == 15 && imm[1][1] == 22, "integer product");

    check(mul(s, 3.0) == 6.0, "scalar times scalar");
    check(all(mul(s, v) == float3(2.0, 4.0, 6.0)) && all(mul(v, s) == mul(s, v)), "scalar and vector");
    float2x2 scaled = mul(a, s);
    check(scaled[0][1] == 4.0 && scaled[1][0] == 6.0 && mul(s, a)[1][1] == 8.0, "scalar and matrix");

    // A 2x3 matrix times its 3x2 transpose is the 2x2 matrix of row dot products.
    float3x2 tall = transpose(wide);
    check(
        tall[0][0] == 1.0 && tall[0][1] == 4.0 && tall[1][0] == 2.0 && tall[1][1] == 5.0 &&
            tall[2][0] == 3.0 && tall[2][1] == 6.0,
        "transpose");
    float2x2 gram = mul(wide, tall);
    check(
        gram[0][0] == 14.0 && gram[0][1] == 32.0 && gram[1][0] == 32.0 && gram[1][1] == 77.0,
        "non-square product");
    float2 projected = mul(wide, v);
    check(projected.x == 14.0 && projected.y == 32.0, "non-square matrix times vector");

    int2x2 imt = transpose(im);
    check(imt[0][1] == 3 && imt[1][0] == 2, "integer transpose");
    bool2x2 flags = bool2x2(true, s > 5.0, true, false);
    bool2x2 flagsTransposed = transpose(flags);
    check(flagsTransposed[0][1] && !flagsTransposed[1][0], "bool transpose");
}

[noinline]
void checkAngles(float one, float inf, float nan)
{
    check(isNear(atan(one), 0.7853982) && atan(one - 1.0) == 0.0, "atan");
    check(isNear(atan(-2.5 * one), -1.19029) && isNear(atan(-inf), -1.5707964), "atan range");
    check(isnan(atan(nan)), "atan of NaN");
    float2 angles = atan(float2(one, 0.5 * one));
    check(isNear(angles.x, 0.7853982) && isNear(angles.y, 0.4636476), "vector atan");
    check(isNear(atan(float2x2(one, one, one, 0.5))[1][1], 0.4636476), "matrix atan");

    check(isNear(acos(0.5 * one), 1.0471976) && isNear(acos(-0.25 * one), 1.8234766), "acos");
    check(acos(one) == 0.0 && isNear(acos(-one), 3.1415927), "acos at the ends of its range");
    check(isNear(acos(one - 1.0), 1.5707964), "acos of zero");
    // Close to one the result is small, and it keeps its relative accuracy.
    check(isNear(acos(0.9999 * one), 0.014143427), "acos near one");
    check(isnan(acos(2.0 * one)) && isnan(acos(nan)), "acos outside its domain");
    float2 arcs = acos(float2(0.5 * one, -one));
    check(isNear(arcs.x, 1.0471976) && isNear(arcs.y, 3.1415927), "vector acos");
}

[noinline]
void checkRounding(float one, float inf, float nan)
{
    float oneHalf = 0.5 * one;
    // A halfway value rounds to its even neighbor.
    check(round(oneHalf) == 0.0 && round(1.5 * one) == 2.0 && round(2.5 * one) == 2.0, "round ties");
    check(round(3.5 * one) == 4.0 && round(-1.5 * one) == -2.0, "round ties");
    check(round(-2.5 * one) == -2.0, "round negative tie");
    check(round(2.4 * one) == 2.0 && round(2.6 * one) == 3.0 && round(-2.6 * one) == -3.0, "round");
    check(round(0.49999997 * one) == 0.0 && round(8388609.0 * one) == 8388609.0, "round is exact");
    check(asuint(round(-oneHalf)) == 0x80000000u && asuint(round(-0.3 * one)) == 0x80000000u, "round sign");
    check(asuint(round(one - 1.0)) == 0u, "round of zero");
    check(asuint(round(-(one - 1.0))) == 0x80000000u, "round of negative zero");
    check(round(inf) == inf && round(-inf) == -inf && isnan(round(nan)), "round of non-finite");
    check(all(round(float3(0.5, 1.5, -2.6) * one) == float3(0.0, 2.0, -3.0)), "vector round");
    check(round(float2x2(2.5, 3.5, -0.6, 7.0) * one)[0][1] == 4.0, "matrix round");

    check(trunc(2.7 * one) == 2.0 && trunc(-2.7 * one) == -2.0 && trunc(5.0 * one) == 5.0, "trunc");
    check(asuint(trunc(-oneHalf)) == 0x80000000u && asuint(trunc(oneHalf)) == 0u, "trunc sign");
    check(trunc(inf) == inf && trunc(-inf) == -inf && isnan(trunc(nan)), "trunc of non-finite");
    check(all(trunc(float3(2.7, -2.7, 0.5) * one) == float3(2.0, -2.0, 0.0)), "vector trunc");
}

[noinline]
void checkRemainder(float one, float inf)
{
    // The result has the sign of the dividend.
    check(fmod(-4.0 * one, 3.0) == -1.0 && fmod(4.0 * one, -3.0) == 1.0, "fmod sign");
    check(fmod(5.5 * one, 2.0) == 1.5 && fmod(one, 3.0) == 1.0 && fmod(6.0 * one, 3.0) == 0.0, "fmod");
    check(isnan(fmod(one, one - 1.0)) && isnan(fmod(inf, one)), "fmod without a remainder");
    float2 remainders = fmod(float2(-4.0, 7.5) * one, float2(3.0, 2.0));
    check(remainders.x == -1.0 && remainders.y == 1.5, "vector fmod");

    check(step(one, 2.0) == 1.0 && step(2.0 * one, 1.0) == 0.0 && step(one, 1.0) == 1.0, "step");
    check(all(step(float2(1.0, 3.0) * one, float2(2.0, 2.0)) == float2(1.0, 0.0)), "vector step");

    check(smoothstep(0.0, 2.0 * one, 1.0) == 0.5 && smoothstep(0.0, one, 0.25) == 0.15625, "smoothstep");
    check(smoothstep(0.0, one, -1.0) == 0.0 && smoothstep(0.0, one, 2.0) == 1.0, "smoothstep clamps");
    float2 smooth = smoothstep(float2(0.0, 0.0), float2(2.0, 1.0) * one, float2(1.0, 0.25));
    check(smooth.x == 0.5 && smooth.y == 0.15625, "vector smoothstep");
}

[noinline]
void checkBits(uint zero)
{
    check(countbits(zero) == 0u && countbits(zero + 0xf1u) == 5u, "countbits");
    check(countbits(zero + 0xffffffffu) == 32u && countbits(zero + 0x80000000u) == 1u, "countbits");
    check(countbits(int(zero) - 1) == 32u && countbits(int(zero) + 6) == 2u, "signed countbits");
    uint3 counts = countbits(uint3(zero, zero + 0xf1u, zero + 0xffffffffu));
    check(counts.x == 0u && counts.y == 5u && counts.z == 32u, "vector countbits");
    check(all(countbits(int2(int(zero) - 1, 6)) == uint2(32u, 2u)), "signed vector countbits");
}

[noinline]
void checkSelect(bool yes, float3 a, float3 b, uint zero)
{
    check(select(yes, 1.0, 2.0) == 1.0 && select(!yes, 1.0, 2.0) == 2.0, "scalar select");
    check(select(yes, 7, -7) == 7 && select(!yes, 7u, 9u) == 9u, "integer select");
    check(all(select(yes, a, b) == a) && all(select(!yes, a, b) == b), "select of whole vectors");
    check(select(!yes, yes, !yes) == !yes, "bool select");

    // One `bool` chooses a whole value, whatever its type.
    Sample near = { a, 1u };
    Sample far = { b, 2u };
    Sample picked = select(!yes, near, far);
    check(picked.id == 2u && all(picked.position == b), "struct select");

    // A chosen class reference names the same object as the value it was chosen from. The loop
    // replaces the reference that the previous iteration left in the result.
    Tally low = new Tally(1u);
    Tally high = new Tally(2u);
    for (uint i = 0u; i < 4u; i++)
    {
        Tally chosenTally = select((i & 1u) == 0u, low, high);
        check(chosenTally.count == 1u + (i & 1u), "class select");
    }

    // A vector condition chooses each lane separately.
    float3 smaller = select(a < b, a, b);
    check(smaller.x == 1.0 && smaller.y == 2.0 && smaller.z == 3.0, "vector select");
    float3 larger = a < b ? b : a;
    check(larger.x == 4.0 && larger.y == 5.0 && larger.z == 6.0, "vector conditional operator");
    int3 chosen = select(a < b, int3(1, 2, 3), int3(-1, -2, -3));
    check(chosen.x == 1 && chosen.y == -2 && chosen.z == 3, "integer vector select");
    bool3 flags = select(a < b, bool3(false, false, true), bool3(true, true, false));
    check(!flags.x && flags.y && flags.z, "bool vector select");
    float2x2 rows = select(bool2x2(yes, !yes, !yes, yes), float2x2(1.0, 2.0, 3.0, 4.0), float2x2(-1.0));
    check(rows[0][0] == 1.0 && rows[0][1] == -1.0 && rows[1][0] == -1.0 && rows[1][1] == 4.0, "matrix select");

    // The chosen value is copied unchanged: a NaN keeps its payload and a zero keeps its sign.
    float payload = asfloat(zero + 0x7fa00001u);
    check(asuint(select(yes, payload, 1.0)) == 0x7fa00001u, "select keeps NaN payloads");
    float negativeZero = -float(zero);
    float2 zeros = select(bool2(yes, !yes), float2(negativeZero, 1.0), float2(1.0, negativeZero));
    check(asuint(zeros.x) == 0x80000000u && asuint(zeros.y) == 0x80000000u, "select keeps zero signs");
}

[noinline]
void checkLogical(bool3 p, bool3 q, bool yes, int3 counts)
{
    bool3 both = p && q;
    check(both.x && !both.y && !both.z, "vector and");
    bool3 either = p || q;
    check(either.x && either.y && !either.z, "vector or");
    check(all(and(p, q) == both) && all(or(p, q) == either), "and/or functions");
    check(all(and(yes, p) == p) && !any(and(p, !yes)), "and with a scalar");
    check(all(or(!yes, q) == q) && all(or(q, yes)), "or with a scalar");
    bool3 neither = !(p || q);
    check(!neither.x && !neither.y && neither.z, "not of or");
    check(any(p && q) && !all(p || q), "reductions of logical vectors");

    bool2x2 m = bool2x2(yes, !yes, yes, yes) && bool2x2(yes, yes, !yes, yes);
    check(m[0][0] && !m[0][1] && !m[1][0] && m[1][1], "matrix and");

    // Integer lanes count as true when they are nonzero, so 1 and 2 are both true.
    int3 nonzero = counts && int3(2, 2, 2);
    check(nonzero.x == 1 && nonzero.y == 0 && nonzero.z == 1, "integer vector and");
    int3 either3 = counts || int3(0, 0, 4);
    check(either3.x == 1 && either3.y == 0 && either3.z == 1, "integer vector or");
}

[host]
void main()
{
    uint zero = hgbc_asm { result : $$uint = OpIntLit 0; };
    float floatZero = float(zero);
    float one = floatZero + 1.0;
    float inf = 1.0 / floatZero;
    float nan = floatZero / floatZero;

    checkProducts(
        float3x3(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0) * one,
        float3(1.0, 2.0, 3.0) * one,
        float2x2(1.0, 2.0, 3.0, 4.0) * one,
        float2x2(5.0, 6.0, 7.0, 8.0) * one,
        float2x3(1.0, 2.0, 3.0, 4.0, 5.0, 6.0) * one,
        int2x2(1, 2, 3, 4) + int2x2(int(zero)),
        2.0 * one);
    checkAngles(one, inf, nan);
    checkRounding(one, inf, nan);
    checkRemainder(one, inf);
    checkBits(zero);
    checkSelect(zero == 0u, float3(1.0, 5.0, 3.0) * one, float3(4.0, 2.0, 6.0) * one, zero);
    checkLogical(
        bool3(true, zero == 0u, false),
        bool3(zero == 0u, false, zero != 0u),
        zero == 0u,
        int3(1, 0, 3) + int3(int(zero)));
    print("done");
}

// `select`, `&&`, and `||` on vectors each have an HGBC instruction.
// CHECK-DAG: = OpSelect
// CHECK-DAG: = OpAnd
// CHECK-DAG: = OpOr
// The core module builds the math functions from these instructions.
// CHECK-DAG: OpAtan2
// CHECK-DAG: OpFloor
// CHECK-DAG: OpCeil
// CHECK-DAG: OpRsh
// CHECK-DAG: OpBitAnd
// OUT: done
