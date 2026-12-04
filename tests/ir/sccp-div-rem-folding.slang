//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=FOLD):-target spirv-asm -entry computeMain -stage compute -O0

// IR SCCP folds integer division and remainder in the type of the operands when the result is
// defined. For each type below, the dividends and divisors are the bit patterns of -7, 7, -2, 2,
// MIN + 1 and -1 in that type, so a signed and an unsigned type of the same width give different
// results. The results check that the quotient is truncated toward zero, that the remainder has
// the sign of the dividend, and that a division by -1 folds unless the dividend is MIN.
// `sccp-div-rem-target-defined.slang` covers `MIN / -1` and `MIN % -1`.
//
// The operands are local variables initialized with constants, which the front end does not fold,
// so SCCP folds the operations during IR lowering. The FOLD test checks that no division or
// remainder is left in the SPIR-V. It uses `-O0` so that spirv-opt does not run and cannot fold
// the operations in place of SCCP.
//
// Each result is stored as `int64_t`. The `uint64_t` results with the top bit set therefore print
// as negative numbers.

//TEST_INPUT:ubuffer(data=[0], count=64, stride=8):out,name=outputBuffer
RWStructuredBuffer<int64_t> outputBuffer;

#define DIV_REM_GROUP(T, MINUS_7, MINUS_2, MIN_PLUS_1, MINUS_1, BASE) \
    {                                                                \
        T a0 = MINUS_7;                                              \
        T b0 = T(2);                                                 \
        T a1 = T(7);                                                 \
        T b1 = MINUS_2;                                              \
        T a2 = MINUS_7;                                              \
        T b2 = MINUS_2;                                              \
        T a3 = MIN_PLUS_1;                                           \
        T b3 = MINUS_1;                                              \
        outputBuffer[BASE + 0] = int64_t(a0 / b0);                   \
        outputBuffer[BASE + 1] = int64_t(a0 % b0);                   \
        outputBuffer[BASE + 2] = int64_t(a1 / b1);                   \
        outputBuffer[BASE + 3] = int64_t(a1 % b1);                   \
        outputBuffer[BASE + 4] = int64_t(a2 / b2);                   \
        outputBuffer[BASE + 5] = int64_t(a2 % b2);                   \
        outputBuffer[BASE + 6] = int64_t(a3 / b3);                   \
        outputBuffer[BASE + 7] = int64_t(a3 % b3);                   \
    }

[numthreads(1, 1, 1)]
void computeMain()
{
    DIV_REM_GROUP(int8_t, int8_t(-7), int8_t(-2), int8_t(-127), int8_t(-1), 0)
    DIV_REM_GROUP(uint8_t, uint8_t(0xF9), uint8_t(0xFE), uint8_t(0x81), uint8_t(0xFF), 8)
    DIV_REM_GROUP(int16_t, int16_t(-7), int16_t(-2), int16_t(-32767), int16_t(-1), 16)
    DIV_REM_GROUP(
        uint16_t,
        uint16_t(0xFFF9),
        uint16_t(0xFFFE),
        uint16_t(0x8001),
        uint16_t(0xFFFF),
        24)
    DIV_REM_GROUP(int, -7, -2, -2147483647, -1, 32)
    DIV_REM_GROUP(uint, 0xFFFFFFF9U, 0xFFFFFFFEU, 0x80000001U, 0xFFFFFFFFU, 40)
    DIV_REM_GROUP(int64_t, -7ll, -2ll, -9223372036854775807ll, -1ll, 48)
    DIV_REM_GROUP(
        uint64_t,
        0xFFFFFFFFFFFFFFF9ull,
        0xFFFFFFFFFFFFFFFEull,
        0x8000000000000001ull,
        0xFFFFFFFFFFFFFFFFull,
        56)
}

// FOLD-NOT: Op{{[SU]Div|SRem|SMod|UMod}}

// CHECK: type: int64_t
// int8_t
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}127{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// uint8_t
// CHECK-NEXT: {{^}}124{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}249{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}129{{$}}
// int16_t
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}32767{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// uint16_t
// CHECK-NEXT: {{^}}32764{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}65529{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}32769{{$}}
// int
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}2147483647{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// uint
// CHECK-NEXT: {{^}}2147483644{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}4294967289{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}2147483649{{$}}
// int64_t
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}3{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}9223372036854775807{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// uint64_t
// CHECK-NEXT: {{^}}9223372036854775804{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-9223372036854775807{{$}}
