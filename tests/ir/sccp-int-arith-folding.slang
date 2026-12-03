//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=FOLD):-target spirv-asm -entry computeMain -stage compute -O0

// IR SCCP folds every integer arithmetic and bitwise operation whose result is defined, in the
// type of the operands. For each type below, the test applies each operation once:
//
// - `+`, `-`, `*`, unary `-`, `&`, `|`, `^` and `~` on `a`, `b` and `c`, which are the bit
//   patterns of -7, 3 and 0xA5A5... in the type;
// - `+`, `-`, `*` and unary `-` on MAX and MIN of the type, where the result wraps around. A
//   wrapping result is defined and the same on every target, so SCCP folds it too;
// - one valid case each of `/`, `%`, `<<` and `>>`.
//
// The results check that each operation is computed in the type and its result is truncated to
// the type. For example, `~b` is 252 for `uint8_t`, not a 64-bit value. Division, remainder,
// shifts and comparisons have their own tests: `sccp-div-rem-folding.slang`,
// `sccp-shift-folding.slang` and `sccp-int-compare-folding.slang`.
//
// The operands are local variables initialized with constants, which the front end does not fold,
// so SCCP folds the operations during IR lowering. The FOLD test checks that no arithmetic or
// bitwise instruction is left in the SPIR-V. It uses `-O0` so that spirv-opt does not run and
// cannot fold the operations in place of SCCP.
//
// Each result is stored as `int64_t`. The `uint64_t` results with the top bit set therefore print
// as negative numbers.

//TEST_INPUT:ubuffer(data=[0], count=128, stride=8):out,name=outputBuffer
RWStructuredBuffer<int64_t> outputBuffer;

#define ARITH_GROUP(T, MINUS_7, A5_PATTERN, MAX, MIN, BASE) \
    {                                                       \
        T a = MINUS_7;                                      \
        T b = T(3);                                         \
        T c = A5_PATTERN;                                   \
        T maxValue = MAX;                                   \
        T minValue = MIN;                                   \
        outputBuffer[BASE + 0] = int64_t(a + b);            \
        outputBuffer[BASE + 1] = int64_t(a - b);            \
        outputBuffer[BASE + 2] = int64_t(a * b);            \
        outputBuffer[BASE + 3] = int64_t(maxValue + T(1));  \
        outputBuffer[BASE + 4] = int64_t(minValue - T(1));  \
        outputBuffer[BASE + 5] = int64_t(maxValue * T(2));  \
        outputBuffer[BASE + 6] = int64_t(-a);               \
        outputBuffer[BASE + 7] = int64_t(-minValue);        \
        outputBuffer[BASE + 8] = int64_t(a & c);            \
        outputBuffer[BASE + 9] = int64_t(a | c);            \
        outputBuffer[BASE + 10] = int64_t(a ^ c);           \
        outputBuffer[BASE + 11] = int64_t(~b);              \
        outputBuffer[BASE + 12] = int64_t(a / b);           \
        outputBuffer[BASE + 13] = int64_t(a % b);           \
        outputBuffer[BASE + 14] = int64_t(a << 2);          \
        outputBuffer[BASE + 15] = int64_t(a >> 1);          \
    }

[numthreads(1, 1, 1)]
void computeMain()
{
    ARITH_GROUP(int8_t, int8_t(-7), int8_t(0xA5), int8_t(127), int8_t(-128), 0)
    ARITH_GROUP(uint8_t, uint8_t(0xF9), uint8_t(0xA5), uint8_t(0xFF), uint8_t(0), 16)
    ARITH_GROUP(int16_t, int16_t(-7), int16_t(0xA5A5), int16_t(32767), int16_t(-32768), 32)
    ARITH_GROUP(uint16_t, uint16_t(0xFFF9), uint16_t(0xA5A5), uint16_t(0xFFFF), uint16_t(0), 48)
    ARITH_GROUP(int, -7, int(0xA5A5A5A5U), 2147483647, int(0x80000000U), 64)
    ARITH_GROUP(uint, 0xFFFFFFF9U, 0xA5A5A5A5U, 0xFFFFFFFFU, 0U, 80)
    ARITH_GROUP(
        int64_t,
        -7ll,
        int64_t(0xA5A5A5A5A5A5A5A5ull),
        9223372036854775807ll,
        int64_t(0x8000000000000000ull),
        96)
    ARITH_GROUP(
        uint64_t,
        0xFFFFFFFFFFFFFFF9ull,
        0xA5A5A5A5A5A5A5A5ull,
        0xFFFFFFFFFFFFFFFFull,
        0ull,
        112)
}

// FOLD-NOT: Op{{IAdd|ISub|IMul|SNegate|Bitwise(And|Or|Xor)|Not|[SU]Div|SRem|SMod|UMod|Shift}}

// CHECK: type: int64_t
// int8_t
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-10{{$}}
// CHECK-NEXT: {{^}}-21{{$}}
// CHECK-NEXT: {{^}}-128{{$}}
// CHECK-NEXT: {{^}}127{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}-128{{$}}
// CHECK-NEXT: {{^}}-95{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}92{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-28{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// uint8_t
// CHECK-NEXT: {{^}}252{{$}}
// CHECK-NEXT: {{^}}246{{$}}
// CHECK-NEXT: {{^}}235{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}255{{$}}
// CHECK-NEXT: {{^}}254{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}161{{$}}
// CHECK-NEXT: {{^}}253{{$}}
// CHECK-NEXT: {{^}}92{{$}}
// CHECK-NEXT: {{^}}252{{$}}
// CHECK-NEXT: {{^}}83{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}228{{$}}
// CHECK-NEXT: {{^}}124{{$}}
// int16_t
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-10{{$}}
// CHECK-NEXT: {{^}}-21{{$}}
// CHECK-NEXT: {{^}}-32768{{$}}
// CHECK-NEXT: {{^}}32767{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}-32768{{$}}
// CHECK-NEXT: {{^}}-23135{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}23132{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-28{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// uint16_t
// CHECK-NEXT: {{^}}65532{{$}}
// CHECK-NEXT: {{^}}65526{{$}}
// CHECK-NEXT: {{^}}65515{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}65535{{$}}
// CHECK-NEXT: {{^}}65534{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}42401{{$}}
// CHECK-NEXT: {{^}}65533{{$}}
// CHECK-NEXT: {{^}}23132{{$}}
// CHECK-NEXT: {{^}}65532{{$}}
// CHECK-NEXT: {{^}}21843{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}65508{{$}}
// CHECK-NEXT: {{^}}32764{{$}}
// int
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-10{{$}}
// CHECK-NEXT: {{^}}-21{{$}}
// CHECK-NEXT: {{^}}-2147483648{{$}}
// CHECK-NEXT: {{^}}2147483647{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}-2147483648{{$}}
// CHECK-NEXT: {{^}}-1515870815{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}1515870812{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-28{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// uint
// CHECK-NEXT: {{^}}4294967292{{$}}
// CHECK-NEXT: {{^}}4294967286{{$}}
// CHECK-NEXT: {{^}}4294967275{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}4294967295{{$}}
// CHECK-NEXT: {{^}}4294967294{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}2779096481{{$}}
// CHECK-NEXT: {{^}}4294967293{{$}}
// CHECK-NEXT: {{^}}1515870812{{$}}
// CHECK-NEXT: {{^}}4294967292{{$}}
// CHECK-NEXT: {{^}}1431655763{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}4294967268{{$}}
// CHECK-NEXT: {{^}}2147483644{{$}}
// int64_t
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-10{{$}}
// CHECK-NEXT: {{^}}-21{{$}}
// CHECK-NEXT: {{^}}-9223372036854775808{{$}}
// CHECK-NEXT: {{^}}9223372036854775807{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}-9223372036854775808{{$}}
// CHECK-NEXT: {{^}}-6510615555426900575{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}6510615555426900572{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-28{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// uint64_t
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}-10{{$}}
// CHECK-NEXT: {{^}}-21{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}-2{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-6510615555426900575{{$}}
// CHECK-NEXT: {{^}}-3{{$}}
// CHECK-NEXT: {{^}}6510615555426900572{{$}}
// CHECK-NEXT: {{^}}-4{{$}}
// CHECK-NEXT: {{^}}6148914691236517203{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-28{{$}}
// CHECK-NEXT: {{^}}9223372036854775804{{$}}
