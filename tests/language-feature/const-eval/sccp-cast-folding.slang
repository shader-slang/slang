//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type

// IR SCCP folding of cast instructions. `evalCast` in the SCCP pass folds a cast of an integer
// constant to a floating-point type, in `static const` initializers, which are lowered to global
// constants, and in function bodies.
//
// The int-to-float fold reads the constant in its source type, so an unsigned 64-bit value with
// the top bit set converts to its unsigned value. The constant's payload is an `IRIntegerValue`,
// which stores such a value as a negative number, and reading it as signed used to fold
// `float(0xFFFFFFFFFFFFFFFFull)` to -1.0. This test covers that case for `float`, `double` and
// `half` destinations, in initializers and in function bodies, alongside the neighboring folds:
// signed and narrower integer sources, `bool` sources, enum constants (which lower through the
// same unsigned 64-bit intermediate as the run-time conversion), casts between integer widths,
// casts from integer to `bool`, casts from floating point to integer in and out of range, and
// `bit_cast`.

enum Color : uint64_t
{
    Bad = 0xFFFFFFFFFFFFFFFFull,
    Zero = 0,
};

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outBuf
RWStructuredBuffer<float> outBuf;

static const float kFromConst = float(0xFFFFFFFFFFFFFFFFull);

[numthreads(1, 1, 1)]
void computeMain()
{
    uint64_t x = 0xFFFFFFFFFFFFFFFFull;
    uint64_t y = x + uint64_t(outBuf[0]); // not a compile-time constant

    outBuf[0] = float(x);                // folded by SCCP
    outBuf[1] = float(double(x) / 1e19); // folded by SCCP, through double
    outBuf[2] = kFromConst;              // static const initializer
    outBuf[3] = float(y);                // computed at run time

    // Signed and narrower integer sources.
    outBuf[4] = float(int64_t(0x8000000000000000ull));
    outBuf[5] = float(int64_t(0x7FFFFFFFFFFFFFFFull));
    outBuf[6] = float(0xFFFFFFFFu);
    outBuf[7] = float(-1);
    outBuf[8] = float(uint8_t(255));
    outBuf[9] = float(int8_t(-128));

    // Boolean sources.
    outBuf[10] = float(true);
    outBuf[11] = float(false);

    // A `half` destination with an exactly representable value.
    outBuf[12] = float(half(40000ull));

    // An enum constant lowers to the same unsigned 64-bit intermediate as the run-time
    // conversion, so the folded and the run-time conversion agree.
    outBuf[13] = float(Color::Bad);

    // Integer to boolean.
    outBuf[14] = float(bool(0xFFFFFFFFFFFFFFFFull));
    outBuf[15] = float(bool(0));

    // Casts between integer widths.
    outBuf[16] = float(uint(uint64_t(0xFFFFFFFFFFFFFFFFull)));
    outBuf[17] = float(int8_t(uint8_t(200u)));
    outBuf[18] = float(uint64_t(uint8_t(255u)));
    outBuf[19] = float(int64_t(uint64_t(0xFFFFFFFFFFFFFFFFull)));

    // 16-bit integer widths.
    outBuf[20] = float(uint64_t(uint16_t(65535u)));
    outBuf[21] = float(int16_t(uint16_t(65535u)));

    // Floating-point to integer. In range the cast folds; out of range it is left unfolded
    // and computed at run time, where the result is target-defined (cpu and vk disagree),
    // so its CHECK matches any value.
    outBuf[22] = float(int(42.75));
    outBuf[23] = float(uint8_t(300.0f));

    // Bit casts.
    outBuf[24] = float(bit_cast<uint>(1.0f));
    outBuf[25] = float(bit_cast<double>(uint64_t(0x3FF0000000000000ull)));

    // A `half` destination with the top bit set: the value overflows `half`, and the fold
    // converts to +inf like the run-time conversion does.
    outBuf[26] = float(half(0xFFFFFFFFFFFFFFFFull));
}

// Each `CHECK-NEXT` matches one full output line, so a folded value cannot slide by on the
// `.000000` remainder of the previous line. The whole pattern lives in one `{{...}}` block:
// text between two blocks is matched literally, so the escaped dot must stay inside the regex.
// CHECK: type: float
// CHECK-NEXT: {{^18446744073709551616\.000000$}}
// CHECK-NEXT: {{^1\.844674$}}
// CHECK-NEXT: {{^18446744073709551616\.000000$}}
// CHECK-NEXT: {{^18446744073709551616\.000000$}}
// CHECK-NEXT: {{^-9223372036854775808\.000000$}}
// CHECK-NEXT: {{^9223372036854775808\.000000$}}
// CHECK-NEXT: {{^4294967296\.000000$}}
// CHECK-NEXT: {{^-1\.000000$}}
// CHECK-NEXT: {{^255\.000000$}}
// CHECK-NEXT: {{^-128\.000000$}}
// CHECK-NEXT: {{^1\.000000$}}
// CHECK-NEXT: {{^0\.000000$}}
// CHECK-NEXT: {{^40000\.000000$}}
// CHECK-NEXT: {{^18446744073709551616\.000000$}}
// CHECK-NEXT: {{^1\.000000$}}
// CHECK-NEXT: {{^0\.000000$}}
// CHECK-NEXT: {{^4294967296\.000000$}}
// CHECK-NEXT: {{^-56\.000000$}}
// CHECK-NEXT: {{^255\.000000$}}
// CHECK-NEXT: {{^-1\.000000$}}
// CHECK-NEXT: {{^65535\.000000$}}
// CHECK-NEXT: {{^-1\.000000$}}
// CHECK-NEXT: {{^42\.000000$}}
// CHECK-NEXT: {{^[0-9]+(\.[0-9]+)?$}}
// CHECK-NEXT: {{^1065353216\.000000$}}
// CHECK-NEXT: {{^1\.000000$}}
// CHECK-NEXT: {{^inf$}}
