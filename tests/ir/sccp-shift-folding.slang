//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=FOLD):-target spirv-asm -entry computeMain -stage compute -O0

// IR SCCP folds a shift whose count is in [0, width) in the type of the shifted value. For each
// type below, `a` has its top and bottom bits set, and it is shifted by 0, 1 and width - 1 in both
// directions. The results check that a left shift is narrowed to the type, and that a right shift
// fills with the sign bit for a signed type and with zeros for an unsigned type.
//
// `a` is a local variable initialized with a constant, which the front end does not fold, so SCCP
// folds the shifts during IR lowering. The FOLD test checks that no shift is left in the SPIR-V.
// It uses `-O0` so that spirv-opt does not run and cannot fold the shifts in place of SCCP.
//
// Each result is stored as `int64_t`. The `uint64_t` results with the top bit set therefore print
// as negative numbers.

//TEST_INPUT:ubuffer(data=[0], count=48, stride=8):out,name=outputBuffer
RWStructuredBuffer<int64_t> outputBuffer;

#define SHIFT_GROUP(T, A, WIDTH, BASE)                      \
    {                                                       \
        T a = A;                                            \
        outputBuffer[BASE + 0] = int64_t(a << 0);           \
        outputBuffer[BASE + 1] = int64_t(a << 1);           \
        outputBuffer[BASE + 2] = int64_t(a << (WIDTH - 1)); \
        outputBuffer[BASE + 3] = int64_t(a >> 0);           \
        outputBuffer[BASE + 4] = int64_t(a >> 1);           \
        outputBuffer[BASE + 5] = int64_t(a >> (WIDTH - 1)); \
    }

[numthreads(1, 1, 1)]
void computeMain()
{
    SHIFT_GROUP(int8_t, int8_t(-127), 8, 0)
    SHIFT_GROUP(uint8_t, uint8_t(0x81), 8, 6)
    SHIFT_GROUP(int16_t, int16_t(-32767), 16, 12)
    SHIFT_GROUP(uint16_t, uint16_t(0x8001), 16, 18)
    SHIFT_GROUP(int, int(-2147483647), 32, 24)
    SHIFT_GROUP(uint, 0x80000001U, 32, 30)
    SHIFT_GROUP(int64_t, -9223372036854775807ll, 64, 36)
    SHIFT_GROUP(uint64_t, 0x8000000000000001ull, 64, 42)
}

// FOLD-NOT: Op{{ShiftLeftLogical|ShiftRightLogical|ShiftRightArithmetic}}

// CHECK: type: int64_t
// int8_t
// CHECK-NEXT: {{^}}-127{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}-128{{$}}
// CHECK-NEXT: {{^}}-127{{$}}
// CHECK-NEXT: {{^}}-64{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// uint8_t
// CHECK-NEXT: {{^}}129{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}128{{$}}
// CHECK-NEXT: {{^}}129{{$}}
// CHECK-NEXT: {{^}}64{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// int16_t
// CHECK-NEXT: {{^}}-32767{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}-32768{{$}}
// CHECK-NEXT: {{^}}-32767{{$}}
// CHECK-NEXT: {{^}}-16384{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// uint16_t
// CHECK-NEXT: {{^}}32769{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}32768{{$}}
// CHECK-NEXT: {{^}}32769{{$}}
// CHECK-NEXT: {{^}}16384{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// int
// CHECK-NEXT: {{^}}-2147483647{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}-2147483648{{$}}
// CHECK-NEXT: {{^}}-2147483647{{$}}
// CHECK-NEXT: {{^}}-1073741824{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// uint
// CHECK-NEXT: {{^}}2147483649{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}2147483648{{$}}
// CHECK-NEXT: {{^}}2147483649{{$}}
// CHECK-NEXT: {{^}}1073741824{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// int64_t
// CHECK-NEXT: {{^}}-9223372036854775807{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}-9223372036854775808{{$}}
// CHECK-NEXT: {{^}}-9223372036854775807{{$}}
// CHECK-NEXT: {{^}}-4611686018427387904{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// uint64_t
// CHECK-NEXT: {{^}}-9223372036854775807{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}-9223372036854775808{{$}}
// CHECK-NEXT: {{^}}-9223372036854775807{{$}}
// CHECK-NEXT: {{^}}4611686018427387904{{$}}
// CHECK-NEXT: {{^}}1{{$}}
