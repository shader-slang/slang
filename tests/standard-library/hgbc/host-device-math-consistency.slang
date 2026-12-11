// TEST:INTERPRET(hgvm): -api vulkan
// TEST:INTERPRET(hgvm): -api cuda
// TEST:INTERPRET(hgvm): -api d3d12

// Evaluates each host-lowered operation once in HGVM host code and once in a GPU dispatch with the
// same edge-case inputs, then compares the results.
//
// Consider `int(asfloat(0x7fc00000u))`: HGVM converts NaN to zero, and so must every GPU backend,
// or host code and device code would disagree about the same expression. Integer-valued results
// must therefore match exactly. Float-valued results may differ in two documented ways: any NaN
// matches any NaN, because GPUs do not preserve NaN payloads through arithmetic, and subnormal
// inputs or results may be flushed to zero, as D3D12 and most Vulkan drivers do. Approximate math
// such as `rsqrt` may additionally differ by a few units in the last place. A shift by an amount
// of 32 or more is undefined behavior, so the shift cases are compared only for amounts below 32.
//
// The CUDA variant is a known failure listed in tests/expected-failure-h-slang.txt: Slang's CUDA
// output rounds a halfway value such as 2.5 away from zero, so cases 34 and 65 differ.

import slang.compute.buffer_utils;
import slang.runtime;

static const uint kInputCount = 20;
static const uint kCaseCount = 96;
static const uint kNoMismatch = 0xffffffffu;

static const uint kInputs[kInputCount] = {
    0u,
    1u,          // smallest subnormal float
    31u,
    32u,
    33u,
    0xffffffffu, // -1 as int, NaN as float
    0x80000000u, // INT_MIN, -0.0
    0x7fffffffu,
    0x3f800000u, // 1.0
    0xbfc00000u, // -1.5
    0x4f32d05eu, // 3e9
    0xcf32d05eu, // -3e9
    0x7f800000u, // +inf
    0xff800000u, // -inf
    0x7fc00000u, // quiet NaN
    0x7fa00001u, // NaN with a payload
    0x40200000u, // 2.5
    0x477fe000u, // 65504, the largest half
    0x47800000u, // 65536, beyond half
    0xc0490fdbu, // -pi
};

/// Describes how one case's host and device results are compared.
enum class ResultKind
{
    Integer,
    ExactFloat,
    ApproximateFloat,
}

ResultKind getResultKind(uint caseIndex)
{
    switch (caseIndex)
    {
    case 9:
    case 12:
    case 13:
    case 14:
    case 18:
    case 19:
    case 20:
    case 29:
    case 30:
    case 34:
    case 35:
    case 37:
    case 40:
    case 43:
    case 50:
    case 54:
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 68:
    case 69:
    case 71:
    case 72:
    case 74:
        return ResultKind.ExactFloat;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 32:
    case 33:
    case 36:
    case 38:
    case 42:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
    case 51:
    case 52:
    case 53:
    case 55:
    case 66:
    case 67:
    case 83:
    case 84:
    case 87:
    case 88:
    case 91:
    case 92:
        return ResultKind.ApproximateFloat;
    default:
        return ResultKind.Integer;
    }
}

/// Evaluates one operation on two input bit patterns and returns the result's bits.
[noinline]
uint evaluate(uint caseIndex, uint a, uint b)
{
    float fa = asfloat(a);
    float fb = asfloat(b);
    int ia = asint(a);
    int ib = asint(b);
    // Most library functions are compared on a bounded range, where GPU results stay accurate.
    float x = clamp(fa, -8.0, 8.0);
    float y = clamp(fb, -8.0, 8.0);
    float finiteA = isnan(fa) ? 0.25 : fa;
    float finiteB = isnan(fb) ? -0.25 : fb;
    switch (caseIndex)
    {
    case 0:
        return asuint(ia >> ib);
    case 1:
        return a >> b;
    case 2:
        return a << b;
    case 3:
        return a & b;
    case 4:
        return a | b;
    case 5:
        return a ^ b;
    case 6:
        return ~a;
    case 7:
        return 0u - a;
    case 8:
        return asuint(abs(ia));
    case 9:
        return asuint(abs(fa));
    case 10:
        return asuint(int(fa));
    case 11:
        return uint(fa);
    case 12:
        return asuint(float(a));
    case 13:
        return asuint(float(ia));
    case 14:
        // `float(half(x))` is covered by tests/hgbc/host-integer-bitcast-math.slang instead:
        // the NVIDIA Vulkan driver removes the f32-to-f16-to-f32 round trip that SPIR-V requests.
        return asuint(max(fa, fb));
    case 15:
        return isnan(fa) ? 1u : 0u;
    case 16:
        return isinf(fa) ? 1u : 0u;
    case 17:
        return isfinite(fa) ? 1u : 0u;
    case 18:
        return asuint(asfloat(a ^ b) * 1.0);
    case 19:
        return asuint(clamp(fa, -1.0, 1.0));
    case 20:
        return asuint(saturate(fa));
    case 21:
        return asuint(frac(fa));
    case 22:
        return asuint(rsqrt(fa));
    case 23:
        return asuint(rcp(fa));
    case 24:
        return asuint(length(float3(fa, fb, 1.0)));
    case 25:
        return asuint(normalize(float3(fa, fb, 1.0)).x);
    case 26:
        return asuint(cross(float3(fa, fb, 1.0), float3(fb, 1.0, fa)).y);
    case 27:
        return asuint(distance(float2(fa, fb), float2(1.0, -1.0)));
    case 28:
        return (uint3(a, b, a) >> uint3(3u, a, b)).y;
    case 29:
        return asuint(float3(uint3(a, b, 1u)).y);
    case 30:
        return asuint(abs(float2(fa, fb))).y;
    case 31:
        return asuint(int2(float2(fa, fb))).y;
    case 32:
        return asuint(atan(fa));
    case 33:
        // The arc cosine is defined on [-1, 1] only.
        return asuint(acos(clamp(fa, -1.0, 1.0)));
    case 34:
        // Host code rounds a halfway value such as 2.5 or -1.5 to its even neighbor, as D3D12
        // and Vulkan do.
        return asuint(round(fa));
    case 35:
        return asuint(trunc(fa));
    case 36:
        // GPU `fmod` loses accuracy as the quotient grows, so the dividend stays small.
        return asuint(fmod(clamp(fa, -8.0, 8.0), fb < 0.0 ? -1.5 : 1.5));
    case 37:
        // Backends disagree with each other about `step` of a NaN.
        return (isnan(fa) || isnan(fb)) ? 0u : asuint(step(fa, fb));
    case 38:
        return asuint(smoothstep(-2.0, 3.0, clamp(fa, -8.0, 8.0)));
    case 39:
        return countbits(a) | (countbits(ib) << 8);
    case 40:
        // The condition compares integers: GPU compilers turn `select(x < y, x, y)` on floats
        // into `min`, which returns the other operand for a NaN where the comparison picks `y`.
        return asuint(select(bool2(a > b, ia < ib), float2(fa, fb), float2(fb, fa))).y;
    case 41:
        {
            bool2 p = bool2(a > b, ia < ib);
            bool2 q = bool2((a & 1u) != 0u, (b & 2u) != 0u);
            bool2 r = (p && q) || !(p || q);
            uint2 chosen = select(r, uint2(a, b), uint2(b, a));
            return chosen.x ^ (chosen.y << 1) ^ (r.x ? 1u : 0u);
        }
    case 42:
        {
            // The inputs stay finite: the NVIDIA Vulkan driver reorders the sum of products, so
            // `0 * inf + inf * 2` is infinity there and NaN in host code and on D3D12.
            return asuint(mul(float2x2(x, y, 1.0, -1.0), float2(y, 2.0)).x);
        }
    case 43:
        return asuint(transpose(float2x2(fa, fb, 1.0, 2.0))[1][0]);
    case 44:
        return asuint(degrees(fa));
    case 45:
        return asuint(radians(fa));
    case 46:
        return asuint(exp10(x));
    case 47:
        {
            float s;
            float c;
            sincos(x, s, c);
            return asuint(s + 2.0 * c);
        }
    case 48:
        return asuint(cospi(clamp(fa, -2.0, 2.0)) + 2.0 * sinpi(clamp(fb, -2.0, 2.0)));
    case 49:
        // The tangent grows without bound at an argument of one half.
        return asuint(tanpi(clamp(fa, -0.4, 0.4)));
    case 50:
        return asuint(fabs(fa));
    case 51:
        return asuint(fract(fa));
    case 52:
        return asuint(reflect(float3(x, y, 1.0), float3(0.6, 0.0, 0.8)).x);
    case 53:
        {
            // A relative index of 2 gives total internal reflection, which returns zero.
            float3 q = refract(float3(0.6, -0.8, 0.0), float3(0.0, 1.0, 0.0), clamp(fa, 0.0, 2.0));
            return asuint(q.x + q.y);
        }
    case 54:
        return asuint(faceforward(float3(1.0, 2.0, 3.0), float3(x, y, 0.5), float3(y, x, -1.0)).z);
    case 55:
        return asuint(determinant(float3x3(x, 0.5, 0.25, 0.5, y, 0.5, 0.25, 0.5, 1.0)));
    case 56:
        return asuint(fmin(fa, fb));
    case 57:
        return asuint(fmax(fa, fb));
    case 58:
        return asuint(min3(fa, fb, 1.0));
    case 59:
        return asuint(max3(fa, fb, 1.0));
    case 60:
        return asuint(fmin3(fa, fb, 0.5));
    case 61:
        return asuint(fmax3(fa, fb, 0.5));
    case 62:
        return asuint(median3(fa, fb, 0.5));
    case 63:
        return asuint(fmedian3(fa, fb, 0.5));
    case 64:
        return asuint(fdim(fa, fb));
    case 65:
        return asuint(rint(fa));
    case 66:
        return asuint(ldexp(x, y));
    case 67:
        return asuint(ldexp(x, clamp(ib, -8, 8)));
    case 68:
        return asuint(copysign(fa, fb));
    case 69:
        return asuint(nextafter(fa, fb));
    case 70:
        return asuint(mad(ia, ib, 3));
    case 71:
        return asuint(saturate(float2x2(fa, fb, 0.5, -1.0))[0][1]);
    case 72:
        // The reductions are returned as floats so that a subnormal input, which a GPU may read as
        // zero, is compared as the other float cases are.
        return asuint(
            (all(float2x2(fa, fb, 1.0, 2.0)) ? 1.0 : 2.0) + (any(float2x2(fa, 0.0, 0.0, fb)) ? 4.0 : 8.0));
    case 73:
        {
            // The inputs are colors in [0, 1]: HLSL scales by a slightly different constant than
            // the portable definition, which shows in the low bits of much larger values.
            int4 q = D3DCOLORtoUBYTE4(float4(saturate(fa), saturate(fb) * 0.75, 0.5, 1.0));
            return asuint(q.x) ^ (asuint(q.y) << 8) ^ (asuint(q.z) << 16) ^ (asuint(q.w) << 24);
        }
    case 74:
        {
            // Multiples of one quarter in [-8, 8] and their products are exact in a `half`.
            half2 q = half2(trunc(float2(x, y) * 4.0) * 0.25);
            return asuint(dot2add(q, half2(q.y, 1.0h), 0.5));
        }
    case 75:
        return dot4add_u8packed(a, b, 7u);
    case 76:
        return asuint(dot4add_i8packed(a, b, -7));
    case 77:
        {
            uint4 q = unpackUint4x8ToUint32(a);
            return q.x ^ (q.y << 3) ^ (q.z << 6) ^ (q.w << 9);
        }
    case 78:
        {
            uint4 q = uint4(unpackInt4x8ToInt32(a));
            return q.x ^ (q.y << 3) ^ (q.z << 6) ^ (q.w << 9);
        }
    case 79:
        return packUint4x8(uint4(a, b, a ^ b, a + b));
    case 80:
        return packInt4x8(int4(ia, ib, ia - ib, 5));
    case 81:
        return packUint4x8Clamp(int4(ia, ib, ia - ib, 300));
    case 82:
        return packInt4x8Clamp(int4(ia, ib, ia - ib, 300));
    case 83:
        {
            float4 q = unpackUnorm4x8ToFloat(a);
            return asuint(q.x + 2.0 * q.y + 4.0 * q.z + 8.0 * q.w);
        }
    case 84:
        {
            float4 q = unpackSnorm4x8ToFloat(a);
            return asuint(q.x + 2.0 * q.y + 4.0 * q.z + 8.0 * q.w);
        }
    case 85:
        return packUnorm4x8(float4(fa, fb, 0.5, 1.0));
    case 86:
        // SPIR-V packs signed normalized values with an instruction of its own, which leaves the
        // result for a NaN undefined, so `finiteA` and `finiteB` stand in for NaN inputs.
        return packSnorm4x8(float4(finiteA, finiteB, 0.5, -1.0));
    case 87:
        {
            float2 q = unpackUnorm2x16ToFloat(a);
            return asuint(q.x + 2.0 * q.y);
        }
    case 88:
        {
            float2 q = unpackSnorm2x16ToFloat(a);
            return asuint(q.x + 2.0 * q.y);
        }
    case 89:
        return packUnorm2x16(float2(fa, fb));
    case 90:
        return packSnorm2x16(float2(finiteA, finiteB));
    case 91:
        return asuint(log10(fa));
    case 92:
        return asuint(cosh(x));
    case 93:
        return firstbithigh(a) ^ (firstbithigh(ib) << 8);
    case 94:
        return firstbitlow(a) ^ (firstbitlow(ib) << 8);
    default:
        return reversebits(a) + asuint(reversebits(ib)) * 3u;
    }
}

/// Reports whether float bits are zero or subnormal, which GPUs may flush to zero.
bool isZeroOrSubnormal(uint bits)
{
    return (bits & 0x7fffffffu) < 0x00800000u;
}

/// Reports whether a case shifts a 32-bit value by 32 or more, which is undefined behavior.
/// Host code and each GPU backend may give such a shift any result.
bool isUndefinedShift(uint caseIndex, uint a, uint b)
{
    switch (caseIndex)
    {
    case 0:
    case 1:
    case 2:
        // A negative `int` amount in case 0 is also undefined; as a `uint` it is 32 or more.
        return b >= 32u;
    case 28:
        // The compared component, `.y`, shifts `b` by `a`.
        return a >= 32u;
    default:
        return false;
    }
}

/// Compares a host result with a device result for one case.
bool resultsAgree(uint caseIndex, uint a, uint b, uint host, uint device)
{
    if (host == device || isUndefinedShift(caseIndex, a, b))
        return true;
    ResultKind kind = getResultKind(caseIndex);
    if (kind == ResultKind.Integer)
        return false;
    if ((isZeroOrSubnormal(a) && a != 0u && a != 0x80000000u) ||
        (isZeroOrSubnormal(b) && b != 0u && b != 0x80000000u))
        return true;
    float h = asfloat(host);
    float d = asfloat(device);
    if (isnan(h) || isnan(d))
        return isnan(h) && isnan(d);
    if (isZeroOrSubnormal(host) && isZeroOrSubnormal(device))
        return true;
    if (kind == ResultKind.ExactFloat || isinf(h) || isinf(d))
        return false;
    float scale = max(1.0, max(abs(h), abs(d)));
    return abs(h - d) <= scale * 7.62939453125e-6;
}

[host]
void main()
{
    static const uint kPairCount = kInputCount * kInputCount;
    static const uint kTotal = kCaseCount * kPairCount;

    let inputValues = RuntimeArray<uint>::alloc(kInputCount);
    for (uint i = 0; i < kInputCount; ++i)
        inputValues[i] = kInputs[i];
    let inputs = RWStructuredBuffer<uint>::alloc(kInputCount);
    copy(inputs, 0, inputValues, 0, kInputCount);

    let hostValues = RuntimeArray<uint>::alloc(kTotal);
    for (uint i = 0; i < kTotal; ++i)
    {
        uint caseIndex = i / kPairCount;
        uint a = inputValues[(i / kInputCount) % kInputCount];
        uint b = inputValues[i % kInputCount];
        hostValues[i] = evaluate(caseIndex, a, b);
    }
    let expected = RWStructuredBuffer<uint>::alloc(kTotal);
    copy(expected, 0, hostValues, 0, kTotal);

    let outputs = RWStructuredBuffer<uint>::alloc(kTotal);
    Grid(kTotal).dispatch(
        (uint i) =>
        {
            outputs[i] = evaluate(
                i / kPairCount,
                inputs[(i / kInputCount) % kInputCount],
                inputs[i % kInputCount]);
        });

    // Per case: the number of mismatches and the lowest mismatching index.
    let mismatchCounts = RWStructuredBuffer<uint>::alloc(kCaseCount);
    let firstMismatches = RWStructuredBuffer<uint>::alloc(kCaseCount);
    mismatchCounts.fill(0u);
    firstMismatches.fill(kNoMismatch);
    Grid(kTotal).dispatch(
        (uint i) =>
        {
            uint caseIndex = i / kPairCount;
            uint a = inputs[(i / kInputCount) % kInputCount];
            uint b = inputs[i % kInputCount];
            if (!resultsAgree(caseIndex, a, b, expected[i], outputs[i]))
            {
                InterlockedAdd(mismatchCounts[caseIndex], 1u);
                InterlockedMin(firstMismatches[caseIndex], i);
            }
        });

    uint totalMismatches = 0;
    for (uint caseIndex = 0; caseIndex < kCaseCount; ++caseIndex)
    {
        uint count = readBack(mismatchCounts, caseIndex);
        if (count == 0)
            continue;
        totalMismatches += count;
        uint i = readBack(firstMismatches, caseIndex);
        print(format(
            "case {}: {} mismatches; first a {} b {} host {} device {}",
            caseIndex,
            count,
            inputValues[(i / kInputCount) % kInputCount],
            inputValues[i % kInputCount],
            hostValues[i],
            readBack(outputs, i)));
    }
    assert(totalMismatches == 0);
}
