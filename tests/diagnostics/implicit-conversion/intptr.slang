//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion to or from `intptr_t` and `uintptr_t` is allowed but not recommended, because the
// width of these types depends on the target, so no such conversion is portably value-preserving. The
// compiler warns, also for compile-time constants. The exception is a conversion to `intptr_t` or
// `uintptr_t` whose source is an integer literal with the value 0 and no suffix; a suffixed 0 such as
// `0U`, `0L` or `0Z` warns. Literals with a `Z` or `UZ` suffix already have type `intptr_t` or
// `uintptr_t` and need no conversion. These rules come before the `bool` rules, so a `bool` source warns
// too.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

static const int kZero = 0;

void takeIntPtr(intptr_t x) {}
void takeUIntPtr(uintptr_t x) {}
void takeInt(int x) {}

intptr_t returnIntPtr(int i)
{
    return i;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'int' to 'intptr_t' is not recommended
}

int returnInt(intptr_t ip)
{
    return ip;
//CHECK:   ^^ implicit conversion not recommended
//CHECK:   ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
}

void toPointerSized(bool b, int8_t i8, uint8_t u8, int i, uint u, int64_t i64, uint64_t u64, intptr_t ip, uintptr_t up)
{
    intptr_t t1 = i8;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'int8_t' to 'intptr_t' is not recommended
    uintptr_t t2 = u8;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'uint8_t' to 'uintptr_t' is not recommended
    intptr_t t3 = i;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    uintptr_t t4 = u;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'uint' to 'uintptr_t' is not recommended
    intptr_t t5 = i64;
//CHECK:          ^^^ implicit conversion not recommended
//CHECK:          ^^^ implicit conversion from 'int64_t' to 'intptr_t' is not recommended
    uintptr_t t6 = u64;
//CHECK:           ^^^ implicit conversion not recommended
//CHECK:           ^^^ implicit conversion from 'uint64_t' to 'uintptr_t' is not recommended
    intptr_t t7 = up;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'uintptr_t' to 'intptr_t' is not recommended
    uintptr_t t8 = ip;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'intptr_t' to 'uintptr_t' is not recommended
    t3 = i;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    takeIntPtr(i);
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    takeUIntPtr(u);
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'uint' to 'uintptr_t' is not recommended

    // The pointer-sized rules come before the `bool`-to-integer rule.
    intptr_t t9 = b;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'intptr_t' is not recommended
}

void fromPointerSized(intptr_t ip, uintptr_t up)
{
    int8_t f1 = ip;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'intptr_t' to 'int8_t' is not recommended
    int f2 = ip;
//CHECK:     ^^ implicit conversion not recommended
//CHECK:     ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
    uint f3 = up;
//CHECK:      ^^ implicit conversion not recommended
//CHECK:      ^^ implicit conversion from 'uintptr_t' to 'uint' is not recommended
    int64_t f4 = ip;
//CHECK:         ^^ implicit conversion not recommended
//CHECK:         ^^ implicit conversion from 'intptr_t' to 'int64_t' is not recommended
    uint64_t f5 = up;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'uintptr_t' to 'uint64_t' is not recommended
    float f6 = ip;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'intptr_t' to 'float' is not recommended
    double f7 = up;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'uintptr_t' to 'double' is not recommended
    takeInt(ip);
//CHECK:    ^^ implicit conversion not recommended
//CHECK:    ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
}

void constants(intptr_t ip, uintptr_t up)
{
    // A conversion to a pointer-sized type from an unsuffixed integer literal with the value 0: no
    // diagnostic.
    intptr_t z1 = 0;
    uintptr_t z2 = 0;
    uintptr_t z3 = 0x0;
    intptr_t z4 = 0b0;
    takeIntPtr(0);
    bool z7 = ip == 0;
    bool z8 = up > 0;

    // Any other value, a suffixed 0, a constant that is not a literal, and any conversion from a
    // pointer-sized type warn.
    intptr_t c1 = 1;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    uintptr_t c2 = 16;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'int' to 'uintptr_t' is not recommended
    uintptr_t c3 = 0x10;
//CHECK:           ^^^^ implicit conversion not recommended
//CHECK:           ^^^^ implicit conversion from 'int' to 'uintptr_t' is not recommended
    intptr_t c4 = kZero;
//CHECK:          ^^^^^ implicit conversion not recommended
//CHECK:          ^^^^^ implicit conversion from 'int' to 'intptr_t' is not recommended
    int c5 = 5Z;
//CHECK:     ^^ implicit conversion not recommended
//CHECK:     ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
    takeUIntPtr(16);
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'int' to 'uintptr_t' is not recommended
    uintptr_t c8 = 0U;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'uint' to 'uintptr_t' is not recommended
    uintptr_t c9 = 0Z;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'intptr_t' to 'uintptr_t' is not recommended
    intptr_t c10 = 0L;
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'int' to 'intptr_t' is not recommended
    uintptr_t c11 = 0l;
//CHECK:            ^^ implicit conversion not recommended
//CHECK:            ^^ implicit conversion from 'int' to 'uintptr_t' is not recommended
    int c6 = 0Z;
//CHECK:     ^^ implicit conversion not recommended
//CHECK:     ^^ implicit conversion from 'intptr_t' to 'int' is not recommended
    uint64_t c7 = 0UZ;
//CHECK:          ^^^ implicit conversion not recommended
//CHECK:          ^^^ implicit conversion from 'uintptr_t' to 'uint64_t' is not recommended
}

void operands(int i, intptr_t ip, uintptr_t up)
{
    // Operands of another integer type convert to the pointer-sized type and warn.
    intptr_t o1 = ip + 1;
//CHECK:               ^ implicit conversion not recommended
//CHECK:               ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    uintptr_t o2 = up * 2;
//CHECK:                ^ implicit conversion not recommended
//CHECK:                ^ implicit conversion from 'int' to 'uintptr_t' is not recommended
    intptr_t o3 = ip - i;
//CHECK:               ^ implicit conversion not recommended
//CHECK:               ^ implicit conversion from 'int' to 'intptr_t' is not recommended
    bool o4 = up > 1;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'int' to 'uintptr_t' is not recommended

    // Operands that already have the pointer-sized type need no conversion.
    intptr_t s1 = ip + 1Z;
    uintptr_t s2 = up * 2UZ;
    intptr_t s3 = ip + ip;
    uintptr_t s4 = 16UZ;
    intptr_t s5 = -1Z;
}

void explicitConversions(int i, int64_t i64, intptr_t ip, uintptr_t up)
{
    intptr_t e1 = intptr_t(i);
    uintptr_t e2 = (uintptr_t)i64;
    int e3 = int(ip);
    uintptr_t e4 = uintptr_t(ip);
    float e5 = float(up);
}
