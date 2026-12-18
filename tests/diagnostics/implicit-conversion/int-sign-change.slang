//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion between integer types of different signedness is allowed. However, the
// conversion is not recommended when the value can change. That is:
// - signed integer type   --> any unsigned type (diagnose warning)
// - unsigned integer type --> signed type that cannot hold all unsigned values (diagnose warning)
//
// The exceptions where warnings are suppressed are:
// - The compiler knows the "from" value and the value is within the "to" type.
// - The "from" value is a compile-time constant that fits the "to" type's width with either
//   signedness, such as -5 for `uint64_t`.
// - To/from types are same-width integers, unless `-Wsign-conversion` has been enabled (pending
//   GitHub issue #12928.)
//
// See language reference: expressions-conversions.md, "Implicit Type Conversion" for details.

void takeUInt(uint x) {}
void takeInt64(int64_t x) {}

uint returnUInt(int i)
{
    return i;
}

int64_t returnInt64(uint u)
{
    return u;
}

void sameWidth(
    int8_t i8,
    uint8_t u8,
    int i,
    uint u,
    int64_t i64,
    uint64_t u64,
    intptr_t ip,
    uintptr_t up,
    int3 iv,
    uint3 uv)
{
    uint8_t s1 = i8;
    int8_t s2 = u8;
    uint s3 = i;
    int s4 = u;
    uint64_t s5 = i64;
    int64_t s6 = u64;
    uintptr_t s7 = ip;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'intptr_t' to 'uintptr_t' is not recommended
    intptr_t s8 = up;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'uintptr_t' to 'intptr_t' is not recommended
    s3 = i;
    takeUInt(i);
    uint2 sl = { i, i };

    uint3 v1 = iv;
    int3 v2 = uv;
    uint3 v3 = i;

    uint c1 = -1;
    int c2 = 0x80000000;
    int c3 = 4294967295u;
    uint3 c4 = -1;
}

void wider(int8_t i8, uint8_t u8, int16_t i16, uint16_t u16, int i, uint u, int3 iv, uint3 uv)
{
    int16_t w1 = u8;
    uint16_t w2 = i8;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'int8_t' to 'uint16_t' is not recommended
    int w3 = u16;
    uint w4 = i16;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'int16_t' to 'uint' is not recommended
    int64_t w5 = u;
    uint64_t w6 = i;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'int' to 'uint64_t' is not recommended
    w6 = i;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'int' to 'uint64_t' is not recommended
    takeInt64(u);
    int64_t2 wl = { u, u };

    int64_t3 v1 = uv;
    uint64_t3 v2 = iv;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'vector<int,3>' to 'vector<uint64_t,3>' is not recommended
    int64_t3 v3 = u;

    // Constants that fit the destination's width with either signedness: no diagnostic.
    int64_t c1 = 5u;
    uint64_t c2 = 5;
    uint64_t c3 = 0xFFFFFFFF;
    takeInt64(4294967295u);
    uint64_t c4 = -1;
    uint64_t3 c5 = -1;
    uint64_t c6 = -5;
    uint64_t3 c7 = -5;
}
