//TEST:INTERPRET(filecheck=CHECK):

// Signed `MIN / -1`, signed `MIN % -1`, and shifts whose count is negative or at least the width
// of the shifted type have a target-defined value, so IR SCCP leaves them unfolded. The VM
// defines them: `MIN / -1` is `MIN`, `MIN % -1` is 0, and the shift count is masked to the width.
// The VM computed them with the C++ operators before, so `MIN / -1` crashed the interpreter with
// SIGFPE on x86.
//
// Each operation runs twice: with constant operands, which SCCP leaves unfolded, and with
// operands that are computed in a loop, which SCCP cannot fold at all.
//
// An array size of `1 << N` is a compile-time constant when the shift is in range, as for
// `Shifted<3>` below. `tests/byte-code/target-defined-array-size-diagnostic.slang` covers
// `Shifted<32>`, whose size is target-defined.

struct Shifted<let N : int>
{
    int values[1 << N];
}

/// Return `value` after a loop that SCCP cannot evaluate, so that the result is not a constant.
int runtimeInt(int value)
{
    int result = 0;
    for (int i = 0; i < 2; i++)
        result = (i == 0) ? value : result;
    return result;
}

int64_t runtimeInt64(int64_t value)
{
    int64_t result = 0;
    for (int i = 0; i < 2; i++)
        result = (i == 0) ? value : result;
    return result;
}

uint runtimeUInt(uint value)
{
    uint result = 0;
    for (int i = 0; i < 2; i++)
        result = (i == 0) ? value : result;
    return result;
}

void main()
{
    int intMin = int(0x80000000U);
    int minusOne = -1;
    int one = 1;
    int64_t int64Min = int64_t(0x8000000000000000ULL);
    int64_t int64MinusOne = -1;
    int64_t int64One = 1;
    uint uOne = 1;
    uint uHigh = 0x80000000U;

    // CHECK: constant int: -2147483648 0 1 2 -2147483648 -1 0 -128
    printf("constant int: %d %d %d %d %d %d %d %d\n",
        intMin / minusOne,
        intMin % minusOne,
        one << 32,
        one << 33,
        one << minusOne,
        minusOne >> 32,
        256 >> minusOne,
        -256 >> 33);

    // CHECK: runtime int: -2147483648 0 1 2 -2147483648 -1 0 -128
    int rIntMin = runtimeInt(intMin);
    int rMinusOne = runtimeInt(-1);
    int rOne = runtimeInt(1);
    printf("runtime int: %d %d %d %d %d %d %d %d\n",
        rIntMin / rMinusOne,
        rIntMin % rMinusOne,
        rOne << runtimeInt(32),
        rOne << runtimeInt(33),
        rOne << rMinusOne,
        rMinusOne >> runtimeInt(32),
        runtimeInt(256) >> rMinusOne,
        runtimeInt(-256) >> runtimeInt(33));

    // CHECK: constant int64: -9223372036854775808 0 1 2
    printf("constant int64: %lld %lld %lld %lld\n",
        int64Min / int64MinusOne,
        int64Min % int64MinusOne,
        int64One << 64,
        int64One << 65);

    // CHECK: runtime int64: -9223372036854775808 0 1 2
    int64_t rInt64Min = runtimeInt64(int64Min);
    int64_t rInt64MinusOne = runtimeInt64(-1);
    int64_t rInt64One = runtimeInt64(1);
    printf("runtime int64: %lld %lld %lld %lld\n",
        rInt64Min / rInt64MinusOne,
        rInt64Min % rInt64MinusOne,
        rInt64One << runtimeInt64(64),
        rInt64One << runtimeInt64(65));

    // CHECK: constant uint: 1 1073741824
    printf("constant uint: %u %u\n", uOne << 32, uHigh >> 33);

    // CHECK: in-range array size: 8
    Shifted<3> shifted;
    printf("in-range array size: %d\n", shifted.values.getCount());

    // CHECK: runtime uint: 1 1073741824
    printf("runtime uint: %u %u\n",
        runtimeUInt(1) << runtimeUInt(32),
        runtimeUInt(0x80000000U) >> runtimeUInt(33));
}
