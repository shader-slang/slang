//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from an integer type to a narrower integer type is allowed but not recommended.
// For a non-constant source, the compiler warns. For a compile-time constant source, the compiler is
// silent when the value fits the destination's width with either signedness, such as 254 for `int8_t`
// or -32768 for `uint16_t`, and reports an integer constant overflow otherwise. Decimal, binary, and
// hexadecimal literals follow the same rule.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion"; GitHub issue #10516.)

static const int kFits = 100;
static const int kTooLarge = 300;

void takeInt16(int16_t x) {}
void takeInt8(int8_t x) {}

int16_t returnInt16(int i)
{
    return i;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'int' to 'int16_t' is not recommended
}

void nonConstantSources(int16_t i16, int i, uint u, int64_t i64, uint64_t u64, intptr_t ip, int3 iv)
{
    int8_t n1 = i16;
//CHECK:        ^^^ implicit conversion not recommended
//CHECK:        ^^^ implicit conversion from 'int16_t' to 'int8_t' is not recommended
    int16_t n2 = i;
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'int' to 'int16_t' is not recommended
    int n3 = i64;
//CHECK:     ^^^ implicit conversion not recommended
//CHECK:     ^^^ implicit conversion from 'int64_t' to 'int' is not recommended
    uint n4 = u64;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'uint64_t' to 'uint' is not recommended
    int n5 = ip;
//CHECK:     ^^ implicit conversion not recommended
//CHECK:     ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
    intptr_t n6 = i64;
//CHECK:          ^^^ implicit conversion not recommended
//CHECK:          ^^^ implicit conversion from 'int64_t' to 'intptr_t' is not recommended

    // Narrowing combined with a signedness change.
    int16_t n7 = u;
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'uint' to 'int16_t' is not recommended
    uint16_t n8 = i;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'int' to 'uint16_t' is not recommended

    n2 = i;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'int' to 'int16_t' is not recommended
    takeInt16(i);
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'int' to 'int16_t' is not recommended
    int16_t2 nl = { i, u };
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'int' to 'int16_t' is not recommended
//CHECK:               ^ implicit conversion not recommended
//CHECK:               ^ implicit conversion from 'uint' to 'int16_t' is not recommended

    int16_t3 v1 = iv;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'vector<int,3>' to 'vector<int16_t,3>' is not recommended
    int16_t3 v2 = i;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'int' to 'vector<int16_t,3>' is not recommended
    int16_t2x2 m1 = i;
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'int' to 'matrix<int16_t,2,2>' is not recommended
}

void constantSources()
{
    // Values that compile-time evaluation proves unchanged: no diagnostic.
    int8_t c1 = 127;
    int8_t c2 = -128;
    int8_t c3 = -1;
    uint8_t c4 = 255;
    int16_t c5 = 1 + 2;
    int8_t c6 = kFits;
    int8_t c7 = 300 - 200;
    takeInt16(32767);
    int16_t3 c8 = 1;
    int16_t2x2 c9 = 1;

    // Values that fit the destination's width only with the other signedness: no diagnostic.
    int8_t c10 = 128;
    int8_t c11 = 200;
    int8_t c12 = 254;
    uint8_t c13 = -1;
    uint8_t c14 = -128;
    uint16_t c15 = -1;
    uint16_t c16 = (-32767 - 1);
    int16_t c17 = 40000;
    int8_t c18 = 100 + 100;
    takeInt8(255);
    int16_t c19 = 0x8000;
    int8_t c20 = 0xFF;
    int8_t c21 = 0b10000000;
    takeInt8(0xFF);

    // Values that do not fit the destination's width.
    int8_t c22 = 256;
//CHECK:         ^^^ integer constant overflow in conversion
//CHECK:         ^^^ integer value '256' does not fit in type 'int8_t'
    int8_t c23 = -129;
//CHECK:          ^^^ integer constant overflow in conversion
//CHECK:          ^^^ integer value '-129' does not fit in type 'int8_t'
    uint8_t c24 = -129;
//CHECK:           ^^^ integer constant overflow in conversion
//CHECK:           ^^^ integer value '-129' does not fit in type 'uint8_t'
    uint16_t c25 = -32769;
//CHECK:            ^^^^^ integer constant overflow in conversion
//CHECK:            ^^^^^ integer value '-32769' does not fit in type 'uint16_t'
    int16_t c26 = 70000;
//CHECK:          ^^^^^ integer constant overflow in conversion
//CHECK:          ^^^^^ integer value '70000' does not fit in type 'int16_t'
    uint16_t c27 = 65536;
//CHECK:           ^^^^^ integer constant overflow in conversion
//CHECK:           ^^^^^ integer value '65536' does not fit in type 'uint16_t'
    int8_t c28 = kTooLarge;
//CHECK:         ^^^^^^^^^ integer constant overflow in conversion
//CHECK:         ^^^^^^^^^ integer value '300' does not fit in type 'int8_t'
    int8_t c29 = 200 + 100;
//CHECK:             ^ integer constant overflow in conversion
//CHECK:             ^ integer value '300' does not fit in type 'int8_t'
    uint8_t c30 = 0x1FF;
//CHECK:          ^^^^^ integer constant overflow in conversion
//CHECK:          ^^^^^ integer value '511' does not fit in type 'uint8_t'
    takeInt8(256);
//CHECK:     ^^^ integer constant overflow in conversion
//CHECK:     ^^^ integer value '256' does not fit in type 'int8_t'

    // An unsigned 64-bit value prints as unsigned.
    int c31 = 0xFFFFFFFFFFFFFFFF;
//CHECK:      ^^^^^^^^^^^^^^^^^^ integer constant overflow in conversion
//CHECK:      ^^^^^^^^^^^^^^^^^^ integer value '18446744073709551615' does not fit in type 'int'
}
