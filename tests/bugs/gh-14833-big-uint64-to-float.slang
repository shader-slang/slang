//TEST:COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type

// Test that IR SCCP folds an integer-to-floating-point conversion in the source integer type
// (gh-14833). `IRIntLit` stores a `uint64_t` with the top bit set as a negative `IRIntegerValue`,
// and the fold used to convert that stored value as signed, so `float(0xFFFFFFFFFFFFFFFFull)`
// folded to -1.0. A folded conversion must give the same value as the conversion at run time.
//
// Outputs 0, 1, 2 and 4 are unsigned conversions that SCCP folds. Output 3 converts the same
// `uint64_t` value at run time, as the reference. Outputs 5 and 6 fold negative `int64_t`
// constants, which take the signed branch of the fold.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

static const float kFromConst = float(0xFFFFFFFFFFFFFFFFull);

[numthreads(1, 1, 1)]
void computeMain()
{
    float zero = outputBuffer[0];
    uint64_t x = 0xFFFFFFFFFFFFFFFFull;
    uint64_t y = x + uint64_t(zero); // not a compile-time constant
    uint64_t topBit = 0x8000000000000000ull;
    int64_t negative = -5000000000ll;
    int64_t signedTopBit = 0x8000000000000000ull;

    outputBuffer[0] = float(x);                 // folded by SCCP
    outputBuffer[1] = float(double(x) / 1e19L); // folded by SCCP, through double
    outputBuffer[2] = kFromConst;               // static const initializer
    outputBuffer[3] = float(y);                 // computed at run time
    outputBuffer[4] = float(topBit);            // folded by SCCP, only the top bit set
    outputBuffer[5] = float(negative);          // folded by SCCP, negative int64_t
    outputBuffer[6] = float(signedTopBit);      // folded by SCCP, INT64_MIN
}

// CHECK: float
// CHECK-NEXT: {{^}}18446744073709551616.000000{{$}}
// CHECK-NEXT: {{^}}1.844674{{$}}
// CHECK-NEXT: {{^}}18446744073709551616.000000{{$}}
// CHECK-NEXT: {{^}}18446744073709551616.000000{{$}}
// CHECK-NEXT: {{^}}9223372036854775808.000000{{$}}
// CHECK-NEXT: {{^}}-5000000000.000000{{$}}
// CHECK-NEXT: {{^}}-9223372036854775808.000000{{$}}
