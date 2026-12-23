//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):
//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK): -O2

// The object code that LLVM emits for a host program calls functions of the C library: the math
// functions that LLVM does not expand inline, the conversions of `half`, the stack probe of a
// large stack frame, `printf` and the functions that the optimizer replaces it with, and the
// functions that copy, fill, scan and compare memory, which the optimizer makes from loops and
// from chains of comparisons. On Windows, an executable that the LLVM backend builds does not
// link the C runtime library, and `slang-rt` provides these functions, so the link fails if
// `slang-rt` lacks one of them. This test uses each function and compares the result with the
// known value. The line with `-O2` covers the functions that only the optimizer introduces.

// `main` returns 0, and the process ends with that value.
// CHECK: result code = 0

// `rint` rounds a tie to the even integer. The C++ that Slang emits rounds a tie away from zero
// (#15268), so `main` moves the arguments of the tie checks off the tie by this offset in the
// executable of the C++ backend.
#if defined(TARGETS_LLVM)
static const float kTieOffset = 0.0f;
#else
static const float kTieOffset = 0.2f;
#endif

// Prints `name`, and whether `value` is `expected`.
void check(NativeString name, double value, double expected)
{
    printf(name);
    if (abs(value - expected) < 0.0001)
        printf(" ok\n");
    else
        printf(" WRONG %f\n", value);
}

// Returns 1 if `value` is a quiet NaN, and 0 otherwise. A quiet NaN has every bit of the exponent
// and the highest bit of the fraction set.
int isQuietNaN(float value)
{
    return (asuint(value) & 0x7fc00000u) == 0x7fc00000u ? 1 : 0;
}

// Returns the sum of some elements of a table that is larger than a page of the stack, so the
// function probes the stack on Windows.
int sumLargeFrame(int seed)
{
    int table[4000];
    for (int i = 0; i < 4000; i++)
        table[i] = seed + i;
    int sum = 0;
    for (int i = 0; i < 4000; i += 500)
        sum += table[i];
    return sum;
}

static int gSource[600];
static int gDest[600];

// The optimizer turns the loop of `copyGlobals` into `memcpy`, the loop of `shiftDown` into
// `memmove`, and the loop of `clearDest` into `memset`.

// `copyGlobals` copies the first `count` elements of `gSource` to `gDest`.
[noinline]
void copyGlobals(int count)
{
    for (int i = 0; i < count; i++)
        gDest[i] = gSource[i];
}

// `shiftDown` moves the elements 1 to `count` of `gSource` down by one index, so the elements
// that it reads overlap the ones that it writes.
[noinline]
void shiftDown(int count)
{
    for (int i = 0; i < count; i++)
        gSource[i] = gSource[i + 1];
}

// `clearDest` sets the first `count` elements of `gDest` to zero.
[noinline]
void clearDest(int count)
{
    for (int i = 0; i < count; i++)
        gDest[i] = 0;
}

static uint8_t gText[64];

// `countBytes` returns the number of bytes before the first zero byte of `bytes`, which points
// to a sequence of bytes that ends with a zero byte. The optimizer turns its loop into `strlen`.
[noinline]
int64_t countBytes(uint8_t* bytes)
{
    int64_t count = 0;
    while (bytes[count] != 0)
        count++;
    return count;
}

struct Block
{
    uint64_t a0;
    uint64_t a1;
    uint64_t a2;
    uint64_t a3;
    uint64_t a4;
    uint64_t a5;
    uint64_t a6;
    uint64_t a7;
}

// `fillBlock` sets the fields of `block` to multiples of `scale`.
[noinline]
void fillBlock(inout Block block, uint64_t scale)
{
    block.a0 = scale;
    block.a1 = scale * 2;
    block.a2 = scale * 3;
    block.a3 = scale * 4;
    block.a4 = scale * 5;
    block.a5 = scale * 6;
    block.a6 = scale * 7;
    block.a7 = scale * 8;
}

// `sameWhenFilled` returns whether a block that is filled with `leftScale` equals a block that is
// filled with `rightScale`. The optimizer merges the comparisons of the fields into one `memcmp`,
// because the blocks are local variables that the calls of `fillBlock` keep in memory.
[noinline]
bool sameWhenFilled(uint64_t leftScale, uint64_t rightScale)
{
    Block left = {};
    Block right = {};
    fillBlock(left, leftScale);
    fillBlock(right, rightScale);
    if (left.a0 != right.a0)
        return false;
    if (left.a1 != right.a1)
        return false;
    if (left.a2 != right.a2)
        return false;
    if (left.a3 != right.a3)
        return false;
    if (left.a4 != right.a4)
        return false;
    if (left.a5 != right.a5)
        return false;
    if (left.a6 != right.a6)
        return false;
    return left.a7 == right.a7;
}

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    // `argc` is 1, and the optimizer does not know it, so no value below is a constant.
    float one = float(argc);
    double oneD = double(argc);
    float x = 0.5f * one;
    double d = 0.5 * oneD;

    // CHECK: sinf ok
    check("sinf", sin(x), 0.479426);
    // CHECK: sin ok
    check("sin", sin(d), 0.479426);
    // CHECK: cosf ok
    check("cosf", cos(x), 0.877583);
    // CHECK: cos ok
    check("cos", cos(d), 0.877583);
    // CHECK: tanf ok
    check("tanf", tan(x), 0.546302);
    // CHECK: tan ok
    check("tan", tan(d), 0.546302);
    // CHECK: asinf ok
    check("asinf", asin(x), 0.523599);
    // CHECK: asin ok
    check("asin", asin(d), 0.523599);
    // CHECK: acosf ok
    check("acosf", acos(x), 1.047198);
    // CHECK: acos ok
    check("acos", acos(d), 1.047198);
    // CHECK: atanf ok
    check("atanf", atan(x), 0.463648);
    // CHECK: atan ok
    check("atan", atan(d), 0.463648);
    // CHECK: sinhf ok
    check("sinhf", sinh(x), 0.521095);
    // CHECK: sinh ok
    check("sinh", sinh(d), 0.521095);
    // CHECK: coshf ok
    check("coshf", cosh(x), 1.127626);
    // CHECK: cosh ok
    check("cosh", cosh(d), 1.127626);
    // CHECK: tanhf ok
    check("tanhf", tanh(x), 0.462117);
    // CHECK: tanh ok
    check("tanh", tanh(d), 0.462117);
    // CHECK: expf ok
    check("expf", exp(x), 1.648721);
    // CHECK: exp ok
    check("exp", exp(d), 1.648721);
    // CHECK: exp2f ok
    check("exp2f", exp2(x), 1.414214);
    // CHECK: exp2 ok
    check("exp2", exp2(d), 1.414214);
    // CHECK: logf ok
    check("logf", log(x), -0.693147);
    // CHECK: log ok
    check("log", log(d), -0.693147);
    // CHECK: log2f ok
    check("log2f", log2(x), -1.0);
    // CHECK: log2 ok
    check("log2", log2(d), -1.0);
    // CHECK: log10f ok
    check("log10f", log10(x), -0.301030);
    // CHECK: log10 ok
    check("log10", log10(d), -0.301030);

    // CHECK: floorf ok
    check("floorf", floor(x * 5.0f), 2.0);
    // CHECK: floor ok
    check("floor", floor(d * 5.0), 2.0);
    // CHECK: ceilf ok
    check("ceilf", ceil(x * 5.0f), 3.0);
    // CHECK: ceil ok
    check("ceil", ceil(d * 5.0), 3.0);
    // CHECK: truncf ok
    check("truncf", trunc(x * -5.0f), -2.0);
    // CHECK: trunc ok
    check("trunc", trunc(d * -5.0), -2.0);
    // CHECK: roundf ok
    check("roundf", round(x * 5.4f), 3.0);
    // CHECK: round ok
    check("round", round(d * 5.4), 3.0);
    // CHECK: roundevenf ok
    check("roundevenf", rint(x * 5.4f) + rint(x * 4.4f), 5.0);
    // CHECK: roundeven ok
    check("roundeven", rint(d * 5.4) + rint(d * 4.4), 5.0);

    // The ties 2.5 and 3.5 round to 2 and 4. A function that rounds a tie away from zero gives
    // 3 and 4.
    float tieOffset = kTieOffset * one;
    // CHECK: roundevenf tie ok
    check("roundevenf tie", rint(x * 5.0f - tieOffset) + rint(x * 7.0f + tieOffset), 6.0);
    // CHECK: roundeven tie ok
    check("roundeven tie", rint(d * 5.0 - tieOffset) + rint(d * 7.0 + tieOffset), 6.0);

    // CHECK: powf ok
    check("powf", pow(x, x * 5.0f), 0.176777);
    // CHECK: pow ok
    check("pow", pow(d, d * 5.0), 0.176777);
    // CHECK: fmodf ok
    check("fmodf", fmod(x * 11.0f, x * 4.0f), 1.5);
    // CHECK: fmod ok
    check("fmod", fmod(d * 11.0, d * 4.0), 1.5);
    // CHECK: atan2f ok
    check("atan2f", atan2(x, x * 4.0f), 0.244979);
    // CHECK: atan2 ok
    check("atan2", atan2(d, d * 4.0), 0.244979);
    // CHECK: fmaf ok
    check("fmaf", mad(x, x * 6.0f, x * 0.5f), 1.75);
    // CHECK: fma ok
    check("fma", mad(d, d * 6.0, d * 0.5), 1.75);

    int exponent = 0;
    float mantissa = frexp(x * 12.0f, exponent);
    // CHECK: frexp ok
    check("frexp", mantissa + float(exponent), 3.75);
    // CHECK: ldexp ok
    check("ldexp", ldexp(x * 1.5f, 3), 6.0);
    float integerPart = 0.0f;
    float fraction = modf(x * 5.5f, integerPart);
    // CHECK: modff ok
    check("modff", fraction + integerPart * 10.0f, 20.75);
    double integerPartD = 0.0;
    double fractionD = modf(d * 5.5, integerPartD);
    // CHECK: modf ok
    check("modf", fractionD + integerPartD * 10.0, 20.75);

    // A `half` value converts through `float`, and a `double` value converts to it directly.
    half h = half(x * 0.6f);
    half hFromDouble = half(d * 0.6);
    // CHECK: half ok
    check("half", float(h) + float(hFromDouble), 0.6001);

    // A quiet NaN converts to a quiet NaN of `half`, which converts back to a quiet NaN. An
    // operation on a signaling NaN would raise the invalid exception.
    float quietNaN = asfloat(0x7fc00000u + uint(argc));
    // CHECK: half nan ok
    check("half nan", isQuietNaN(float(half(quietNaN))), 1.0);
    // CHECK: half nan from double ok
    check("half nan from double", isQuietNaN(float(half(double(quietNaN)))), 1.0);
    // The NaN keeps its sign and the payload bits that fit in a `half`: 0xffd23456 converts to
    // the `half` 0xfe91, which converts back to 0xffd22000.
    float negativeNaN = asfloat(0xffd23455u + uint(argc));
    // CHECK: half nan payload ok
    check("half nan payload", double(asuint(float(half(negativeNaN)))), double(0xffd22000u));

    // CHECK: stack ok
    check("stack", sumLargeFrame(argc), 14008.0);

    for (int i = 0; i < 600; i++)
        gSource[i] = i * argc;
    copyGlobals(299 + argc);
    // CHECK: memcpy ok
    check("memcpy", gDest[299] + gDest[300], 299.0);
    shiftDown(99 + argc);
    // CHECK: memmove ok
    check("memmove", gSource[0] + gSource[99] + gSource[100], 201.0);
    clearDest(199 + argc);
    // CHECK: memset ok
    check("memset", gDest[0] + gDest[199] + gDest[200], 200.0);

    // `argc` is 1, so the first 40 bytes of `gText` are not zero, and the bytes after them are.
    for (int i = 0; i < 64; i++)
        gText[i] = i < 39 + argc ? uint8_t(96 + argc) : uint8_t(0);
    // CHECK: strlen ok
    check("strlen", double(countBytes((uint8_t*)__getAddress(gText))), 40.0);

    // The blocks of the first call are equal, and the blocks of the second call differ.
    uint64_t scale = uint64_t(argc) * 3;
    double sameCount = (sameWhenFilled(scale, scale) ? 10.0 : 0.0) +
                       (sameWhenFilled(scale, scale + 2) ? 1.0 : 0.0);
    // CHECK: memcmp ok
    check("memcmp", sameCount, 10.0);

    // The optimizer replaces a `printf` of a text without a format with `puts` or `putchar`.
    // CHECK: puts
    printf("puts\n");
    // CHECK: {{^}}x{{$}}
    printf("x");
    printf("\n");
    return 0;
}
