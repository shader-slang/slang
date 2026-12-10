//TEST:INTERPRET(hgvm,filecheck=OUT): -api default
//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// Core-module functions that host code gets from their portable definitions (`degrees`, `reflect`,
// `determinant`, `fmin`, `median3`, `ldexp`, `nextafter`, the byte packing functions, and others)
// and the ones that have a definition written for HGBC (`log10`, `cosh`, `copysign`,
// `firstbithigh`, `firstbitlow`, `reversebits`, `unpackInt4x8ToInt32`). Inputs come from
// [noinline] parameters so the interpreter executes the bytecode instead of the compiler folding
// constants.

void check(bool condition, String message)
{
    if (!condition)
        hgbc_asm { OpFail $message; };
}

/// Reports whether `value` is within a few units in the last place of `expected`.
bool isNear(float value, float expected)
{
    return abs(value - expected) <= 5e-7 * abs(expected);
}

[noinline]
void checkAngles(float one, float inf, float nan)
{
    float pi = 3.1415927 * one;
    check(isNear(degrees(one), 57.29578) && isNear(degrees(pi), 180.0), "degrees");
    check(isNear(radians(180.0 * one), 3.1415927) && radians(one - 1.0) == 0.0, "radians");
    float2 angles = radians(float2(90.0, 180.0) * one);
    check(isNear(angles.x, 1.5707964) && isNear(angles.y, 3.1415927), "vector radians");
    check(isNear(degrees(float2(1.0, 2.0) * one).y, 114.59156), "vector degrees");
    check(isNear(degrees(float2x2(pi))[1][0], 180.0), "matrix degrees");
    check(isNear(radians(float2x2(180.0 * one))[0][1], 3.1415927), "matrix radians");

    float s;
    float c;
    sincos(one, s, c);
    check(isNear(s, 0.84147096) && isNear(c, 0.5403023), "sincos");
    float2 vs;
    float2 vc;
    sincos(float2(0.0, 1.0) * one, vs, vc);
    check(vs.x == 0.0 && vc.x == 1.0 && isNear(vs.y, 0.84147096) && isNear(vc.y, 0.5403023), "vector sincos");
    float2x2 ms;
    float2x2 mc;
    sincos(float2x2(one), ms, mc);
    check(isNear(ms[1][1], 0.84147096) && isNear(mc[0][1], 0.5403023), "matrix sincos");

    check(cospi(one) == -1.0 && cospi(one - 1.0) == 1.0, "cospi");
    check(sinpi(0.5 * one) == 1.0 && sinpi(one - 1.0) == 0.0, "sinpi");
    check(isNear(tanpi(0.25 * one), 1.0) && tanpi(one - 1.0) == 0.0, "tanpi");
    check(cospi(float2(1.0, 2.0) * one).x == -1.0 && sinpi(float2(0.5, 0.0) * one).x == 1.0, "vector cospi and sinpi");
    check(isNear(tanpi(float2(0.25, 0.0) * one).x, 1.0), "vector tanpi");
}

[noinline]
void checkExponentials(float one, float inf, float nan)
{
    check(isNear(exp10(2.0 * one), 100.0) && exp10(one - 1.0) == 1.0, "exp10");
    check(isNear(exp10(-2.0 * one), 0.01) && exp10(40.0 * one) == inf, "exp10 range");
    check(isNear(exp10(float2(1.0, 3.0) * one).y, 1000.0), "vector exp10");
    check(isNear(exp10(float2x2(2.0 * one))[1][1], 100.0), "matrix exp10");

    check(isNear(log10(1000.0 * one), 3.0) && log10(one) == 0.0, "log10");
    check(isNear(log10(0.001 * one), -3.0), "log10 of a fraction");
    check(log10(one - 1.0) == -inf && log10(inf) == inf, "log10 at the ends of its range");
    check(isnan(log10(-one)) && isnan(log10(nan)), "log10 outside its domain");
    float2 logs = log10(float2(100.0, 0.1) * one);
    check(isNear(logs.x, 2.0) && isNear(logs.y, -1.0), "vector log10");
    check(isNear(log10(float2x2(100.0 * one))[0][1], 2.0), "matrix log10");

    check(isNear(cosh(one), 1.5430806) && cosh(one - 1.0) == 1.0, "cosh");
    check(cosh(-one) == cosh(one) && cosh(100.0 * one) == inf && cosh(-inf) == inf, "cosh is even");
    check(isnan(cosh(nan)), "cosh of NaN");
    float2 hyperbolic = cosh(float2(1.0, 0.0) * one);
    check(isNear(hyperbolic.x, 1.5430806) && hyperbolic.y == 1.0, "vector cosh");
    check(isNear(cosh(float2x2(one))[1][0], 1.5430806), "matrix cosh");

    check(ldexp(1.5 * one, 3.0) == 12.0 && isNear(ldexp(one, 0.5), 1.4142135), "ldexp");
    check(ldexp(one, 200.0) == inf && ldexp(1.5 * one, 3) == 12.0, "ldexp range and integer exponent");
    check(all(ldexp(float2(1.5, 3.0) * one, float2(3.0, -1.0)) == float2(12.0, 1.5)), "vector ldexp");
    check(all(ldexp(float2(1.5, 3.0) * one, int2(3, -1)) == float2(12.0, 1.5)), "vector ldexp with integers");
    check(ldexp(float2x2(1.5 * one), float2x2(3.0))[1][0] == 12.0, "matrix ldexp");
}

[noinline]
void checkGeometry(float one, float3 down, float3 up)
{
    float3 mirrored = reflect(float3(1.0, -1.0, 0.0) * one, up);
    check(mirrored.x == 1.0 && mirrored.y == 1.0 && mirrored.z == 0.0, "reflect");
    check(reflect(2.0 * one, 1.0) == -2.0, "scalar reflect");

    float3 incident = float3(0.6, -0.8, 0.0) * one;
    float3 straight = refract(incident, up, 1.0);
    check(isNear(straight.x, 0.6) && isNear(straight.y, -0.8) && straight.z == 0.0, "refract");
    check(all(refract(incident, up, 2.0) == float3(0.0)), "refract with total internal reflection");
    check(refract(one, one, 0.5) == -1.0, "scalar refract");

    float3 n = float3(1.0, 2.0, 3.0) * one;
    check(all(faceforward(n, down, up) == n), "faceforward keeps a facing normal");
    check(all(faceforward(n, up, up) == -n), "faceforward flips a normal that faces away");
    // An incident vector that is perpendicular to the reference normal counts as facing away.
    check(all(faceforward(n, float3(1.0, 0.0, 0.0) * one, up) == -n), "faceforward at a right angle");

    check(determinant(float2x2(1.0, 2.0, 3.0, 4.0) * one) == -2.0, "2x2 determinant");
    check(determinant(float3x3(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0) * one) == -3.0, "3x3 determinant");
    float4x4 m = float4x4(
        1.0, 0.0, 2.0, -1.0,
        3.0, 0.0, 0.0, 5.0,
        2.0, 1.0, 4.0, -3.0,
        1.0, 0.0, 5.0, 0.0) * one;
    check(determinant(m) == 30.0, "4x4 determinant");
    int zero = int(one) - 1;
    check(determinant(int2x2(1, 2, 3, 4) + int2x2(zero)) == -2, "integer determinant");
    check(determinant(int3x3(2, 0, 0, 0, 3, 0, 0, 0, 4) + int3x3(zero)) == 24, "integer 3x3 determinant");
}

[noinline]
void checkMinMax(float one, float nan, float negativeZero)
{
    float zero = one - 1.0;
    check(fmin(one, 2.0) == 1.0 && fmax(one, 2.0) == 2.0, "fmin and fmax");
    // A NaN operand is ignored.
    check(fmin(nan, one) == 1.0 && fmin(one, nan) == 1.0, "fmin with NaN");
    check(fmax(nan, one) == 1.0 && fmax(one, nan) == 1.0, "fmax with NaN");
    check(asuint(fmin(negativeZero, zero)) == 0x80000000u && asuint(fmin(zero, negativeZero)) == 0x80000000u, "fmin of zeros");
    check(asuint(fmax(negativeZero, zero)) == 0u && asuint(fmax(zero, negativeZero)) == 0u, "fmax of zeros");
    check(all(fmin(float2(1.0, 5.0) * one, float2(2.0, 4.0)) == float2(1.0, 4.0)), "vector fmin");
    check(all(fmax(float2(1.0, 5.0) * one, float2(2.0, 4.0)) == float2(2.0, 5.0)), "vector fmax");

    check(min3(3.0 * one, 1.0, 2.0) == 1.0 && max3(3.0 * one, 1.0, 2.0) == 3.0, "min3 and max3");
    check(fmin3(2.0 * one, 3.0, 1.0) == 1.0 && fmax3(2.0 * one, 3.0, 1.0) == 3.0, "fmin3 and fmax3");
    check(fmin3(nan, 3.0 * one, 2.0) == 2.0 && fmax3(one, nan, 2.0) == 2.0, "fmin3 and fmax3 with NaN");
    float3 low = float3(1.0, 5.0, 3.0) * one;
    float3 mid = float3(2.0, 4.0, 1.0) * one;
    float3 high = float3(3.0, 6.0, 2.0) * one;
    check(all(min3(low, mid, high) == float3(1.0, 4.0, 1.0)), "vector min3");
    check(all(max3(low, mid, high) == float3(3.0, 6.0, 3.0)), "vector max3");
    check(all(fmin3(low, mid, high) == float3(1.0, 4.0, 1.0)), "vector fmin3");
    check(all(fmax3(low, mid, high) == float3(3.0, 6.0, 3.0)), "vector fmax3");

    // The median is the middle value for every order of the operands.
    float a = one;
    float b = 2.0 * one;
    float c = 3.0 * one;
    check(median3(a, b, c) == 2.0 && median3(a, c, b) == 2.0 && median3(b, a, c) == 2.0, "median3");
    check(median3(b, c, a) == 2.0 && median3(c, a, b) == 2.0 && median3(c, b, a) == 2.0, "median3");
    check(fmedian3(c, a, b) == 2.0 && median3(a, a, c) == 1.0, "fmedian3 and repeated operands");
    check(all(median3(low, mid, high) == float3(2.0, 5.0, 2.0)), "vector median3");
    check(all(fmedian3(low, mid, high) == float3(2.0, 5.0, 2.0)), "vector fmedian3");

    check(fdim(3.0 * one, 2.0) == 1.0 && fdim(2.0 * one, 3.0) == 0.0 && fdim(nan, one) == 0.0, "fdim");
    check(all(fdim(float2(3.0, 2.0) * one, float2(2.0, 3.0)) == float2(1.0, 0.0)), "vector fdim");

    check(fabs(-2.0 * one) == 2.0 && asuint(fabs(negativeZero)) == 0u, "fabs");
    check(all(fabs(float2(-2.0, 3.0) * one) == float2(2.0, 3.0)), "vector fabs");
    check(fract(2.75 * one) == 0.75 && fract(-0.25 * one) == 0.75, "fract");
    check(all(fract(float2(2.75, 1.5) * one) == float2(0.75, 0.5)), "vector fract");

    float2x2 clamped = saturate(float2x2(-1.0, 0.5, 2.0, 1.0) * one);
    check(clamped[0][0] == 0.0 && clamped[0][1] == 0.5 && clamped[1][0] == 1.0, "matrix saturate");
    check(saturate(float2x2(nan))[1][1] == 0.0, "matrix saturate of NaN");
    check(all(float2x2(1.0, 2.0, 3.0, 4.0) * one) && !all(float2x2(1.0, 0.0, 3.0, 4.0) * one), "matrix all");
    check(any(float2x2(0.0, 0.0, 3.0, 0.0) * one) && !any(float2x2(zero)), "matrix any");
}

[noinline]
void checkRounding(uint zero, float one, float inf, float nan, float negativeZero)
{
    // A halfway value rounds to its even neighbor.
    check(rint(2.5 * one) == 2.0 && rint(3.5 * one) == 4.0 && rint(-2.5 * one) == -2.0, "rint ties");
    check(rint(2.4 * one) == 2.0 && rint(2.6 * one) == 3.0 && rint(-2.6 * one) == -3.0, "rint");
    check(asuint(rint(-0.5 * one)) == 0x80000000u && rint(inf) == inf && isnan(rint(nan)), "rint edge cases");
    check(all(rint(float3(0.5, 1.5, -2.6) * one) == float3(0.0, 2.0, -3.0)), "vector rint");

    check(copysign(2.0 * one, -one) == -2.0 && copysign(-2.0 * one, one) == 2.0, "copysign");
    // The sign comes from the sign bit, so a negative zero and a negative NaN count as negative.
    float negativeNaN = asfloat(zero + 0xffc00000u);
    float positiveNaN = asfloat(zero + 0x7fc00000u);
    check(copysign(2.0 * one, negativeZero) == -2.0 && copysign(-2.0 * one, one - 1.0) == 2.0, "copysign from zeros");
    check(copysign(2.0 * one, negativeNaN) == -2.0 && copysign(-2.0 * one, positiveNaN) == 2.0, "copysign from NaNs");
    check(asuint(copysign(one - 1.0, -one)) == 0x80000000u, "copysign of zero");
    check(asuint(copysign(positiveNaN, -one)) == 0xffc00000u && asuint(copysign(negativeNaN, one)) == 0x7fc00000u, "copysign of NaN");
    check(all(copysign(float2(2.0, -3.0) * one, float2(-1.0, 1.0)) == float2(-2.0, 3.0)), "vector copysign");
    double wide = double(one);
    check(copysign(2.0 * wide, -wide) == -2.0 && copysign(-2.0 * wide, wide) == 2.0, "double copysign");
    check(copysign(wide, double(negativeZero)) == -1.0, "double copysign from negative zero");
    half narrow = half(one);
    check(copysign(half(2.0h) * narrow, -narrow) == half(-2.0h), "half copysign");

    check(asuint(nextafter(one, 2.0)) == 0x3f800001u && asuint(nextafter(one, 0.0)) == 0x3f7fffffu, "nextafter");
    check(asuint(nextafter(one - 1.0, one)) == 1u && asuint(nextafter(one - 1.0, -one)) == 0x80000001u, "nextafter from zero");
    check(asuint(nextafter(-one, 0.0)) == 0xbf7fffffu && asuint(nextafter(-one, -2.0)) == 0xbf800001u, "nextafter of a negative value");
    check(nextafter(one, one) == 1.0 && isnan(nextafter(nan, one)) && isnan(nextafter(one, nan)), "nextafter without a step");
    check(nextafter(inf, one) == 3.4028235e38 && nextafter(3.4028235e38 * one, inf) == inf, "nextafter across infinity");
    uint2 steps = asuint(nextafter(float2(1.0, 1.0) * one, float2(2.0, 0.0)));
    check(steps.x == 0x3f800001u && steps.y == 0x3f7fffffu, "vector nextafter");
}

[noinline]
void checkBits(uint zero)
{
    int signedZero = int(zero);
    check(firstbithigh(zero) == 0xffffffffu && firstbithigh(zero + 1u) == 0u, "firstbithigh");
    check(firstbithigh(zero + 0x80000000u) == 31u && firstbithigh(zero + 0xf1u) == 7u, "firstbithigh");
    // A negative value reports its highest zero bit, and -1 has none.
    check(firstbithigh(signedZero) == 0xffffffffu && firstbithigh(signedZero - 1) == 0xffffffffu, "signed firstbithigh");
    check(firstbithigh(signedZero - 2) == 0u && firstbithigh(signedZero + 0xf1) == 7u, "signed firstbithigh");
    check(firstbithigh(signedZero + int(0x80000000u)) == 30u, "firstbithigh of the lowest integer");
    uint3 highest = firstbithigh(uint3(zero, zero + 0xf1u, zero + 0x80000000u));
    check(highest.x == 0xffffffffu && highest.y == 7u && highest.z == 31u, "vector firstbithigh");
    check(all(firstbithigh(int2(signedZero - 2, 6)) == uint2(0u, 2u)), "signed vector firstbithigh");

    check(firstbitlow(zero) == 0xffffffffu && firstbitlow(zero + 1u) == 0u, "firstbitlow");
    check(firstbitlow(zero + 0x80000000u) == 31u && firstbitlow(zero + 0xf0u) == 4u, "firstbitlow");
    check(firstbitlow(signedZero - 1) == 0u && firstbitlow(signedZero - 16) == 4u, "signed firstbitlow");
    uint3 lowest = firstbitlow(uint3(zero, zero + 0xf0u, zero + 0x80000000u));
    check(lowest.x == 0xffffffffu && lowest.y == 4u && lowest.z == 31u, "vector firstbitlow");

    check(reversebits(zero + 1u) == 0x80000000u && reversebits(zero + 0xf0u) == 0x0f000000u, "reversebits");
    check(reversebits(zero + 0x12345678u) == 0x1e6a2c48u && reversebits(zero) == 0u, "reversebits");
    check(reversebits(signedZero + 1) == int(0x80000000u) && reversebits(signedZero - 1) == -1, "signed reversebits");
    check(all(reversebits(uint2(zero + 1u, zero + 0x12345678u)) == uint2(0x80000000u, 0x1e6a2c48u)), "vector reversebits");

    check(mad(signedZero + 2, 3, 1) == 7 && mad(zero + 2u, 3u, 1u) == 7u, "integer mad");
    // The product wraps as any other integer product does.
    check(mad(signedZero + 0x7fffffff, 2, 1) == -1, "integer mad overflow");
    check(all(mad(int2(2, -3) + int2(signedZero), int2(3, 4), int2(1, 2)) == int2(7, -10)), "vector integer mad");
    check(mad(int2x2(2) + int2x2(signedZero), int2x2(3), int2x2(1))[1][0] == 7, "matrix integer mad");
}

[noinline]
void checkPacking(uint zero, float one)
{
    check(all(unpackUint4x8ToUint32(zero + 0x04030201u) == uint4(1u, 2u, 3u, 4u)), "unpackUint4x8ToUint32");
    check(all(unpackInt4x8ToInt32(zero + 0x80ff7f01u) == int4(1, 127, -1, -128)), "unpackInt4x8ToInt32");
    // Each packed value keeps its low byte only.
    check(packUint4x8(uint4(0x101u, 0x202u, 0x303u, 0x404u) + uint4(zero)) == 0x04030201u, "packUint4x8");
    check(packInt4x8(int4(-1, 2, -128, 127) + int4(int(zero))) == 0x7f8002ffu, "packInt4x8");
    check(packUint4x8Clamp(int4(-5, 300, 128, 255) + int4(int(zero))) == 0xff80ff00u, "packUint4x8Clamp");
    check(packInt4x8Clamp(int4(-200, 200, -1, 0) + int4(int(zero))) == 0x00ff7f80u, "packInt4x8Clamp");

    float4 unorm = unpackUnorm4x8ToFloat(zero + 0xff000080u);
    check(isNear(unorm.x, 0.5019608) && unorm.y == 0.0 && unorm.z == 0.0 && unorm.w == 1.0, "unpackUnorm4x8ToFloat");
    float4 snorm = unpackSnorm4x8ToFloat(zero + 0x8081007fu);
    // -128 is one step below the range, so it is clamped to -1.
    check(snorm.x == 1.0 && snorm.y == 0.0 && snorm.z == -1.0 && snorm.w == -1.0, "unpackSnorm4x8ToFloat");
    // 0.5 scales to 127.5, which rounds to its even neighbor 128.
    check(packUnorm4x8(float4(0.5, 0.25, 1.0, 2.0) * one) == 0xffff4080u, "packUnorm4x8");
    check(packSnorm4x8(float4(1.0, -1.0, 0.5, -2.0) * one) == 0x8140817fu, "packSnorm4x8");
    check(packUnorm4x8(half4(0.5h, 0.25h, 1.0h, 2.0h) * half(one)) == 0xffff4080u, "packUnorm4x8 of halves");
    check(packSnorm4x8(half4(1.0h, -1.0h, 0.5h, -2.0h) * half(one)) == 0x8140817fu, "packSnorm4x8 of halves");
    check(unpackUnorm4x8ToHalf(zero + 0xff000080u).w == half(1.0h), "unpackUnorm4x8ToHalf");
    check(unpackSnorm4x8ToHalf(zero + 0x8081007fu).z == half(-1.0h), "unpackSnorm4x8ToHalf");

    float2 unorm16 = unpackUnorm2x16ToFloat(zero + 0xffff8000u);
    check(isNear(unorm16.x, 0.50000763) && unorm16.y == 1.0, "unpackUnorm2x16ToFloat");
    float2 snorm16 = unpackSnorm2x16ToFloat(zero + 0x80007fffu);
    check(snorm16.x == 1.0 && snorm16.y == -1.0, "unpackSnorm2x16ToFloat");
    // 0.5 scales to 32767.5, which rounds to its even neighbor 32768.
    check(packUnorm2x16(float2(1.0, 0.5) * one) == 0x8000ffffu, "packUnorm2x16");
    check(packSnorm2x16(float2(-1.0, 1.0) * one) == 0x7fff8001u, "packSnorm2x16");
    check(packUnorm2x16(half2(1.0h, 0.5h) * half(one)) == 0x8000ffffu, "packUnorm2x16 of halves");
    check(packSnorm2x16(half2(-1.0h, 1.0h) * half(one)) == 0x7fff8001u, "packSnorm2x16 of halves");
    check(unpackUnorm2x16ToHalf(zero + 0xffff0000u).y == half(1.0h), "unpackUnorm2x16ToHalf");
    check(unpackSnorm2x16ToHalf(zero + 0x80007fffu).y == half(-1.0h), "unpackSnorm2x16ToHalf");

    check(dot4add_u8packed(zero + 0x01010101u, 0x01010101u, 1u) == 5u, "dot4add_u8packed");
    check(dot4add_u8packed(zero + 0xff0000ffu, 0x02000003u, 0u) == 1275u, "dot4add_u8packed of large bytes");
    // The bytes of 0xff0000ff are -1, 0, 0, and -1 as signed values.
    check(dot4add_i8packed(zero + 0xff0000ffu, 0x02000003u, 10) == 5, "dot4add_i8packed");
    check(dot2add(half2(1.0h, 2.0h) * half(one), half2(3.0h, 4.0h), 0.5) == 11.5, "dot2add");

    // The color is scaled by 255.002 with its red and blue channels exchanged.
    int4 color = D3DCOLORtoUBYTE4(float4(0.25, 0.5, 0.75, 1.0) * one);
    check(color.x == 191 && color.y == 127 && color.z == 63 && color.w == 255, "D3DCOLORtoUBYTE4");
}

[host]
void main()
{
    uint zero = hgbc_asm { result : $$uint = OpIntLit 0; };
    float floatZero = float(zero);
    float one = floatZero + 1.0;
    float inf = 1.0 / floatZero;
    float nan = floatZero / floatZero;
    float negativeZero = -floatZero;

    checkAngles(one, inf, nan);
    checkExponentials(one, inf, nan);
    checkGeometry(one, float3(0.0, -1.0, 0.0) * one, float3(0.0, 1.0, 0.0) * one);
    checkMinMax(one, nan, negativeZero);
    checkRounding(zero, one, inf, nan, negativeZero);
    checkBits(zero);
    checkPacking(zero, one);
    print("done");
}

// The core module builds these functions from HGBC instructions that already exist.
// CHECK-DAG: OpLog
// CHECK-DAG: OpExp
// CHECK-DAG: OpBitAnd
// CHECK-DAG: OpRsh
// OUT: done
