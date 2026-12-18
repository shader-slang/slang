//TEST:SIMPLE(diag=CHECK2026,exit-code=0): -std 2026
//DISABLE_TEST:SIMPLE(diag=CHECK202C,exit-code=0): -std 202c

// Implicit conversion from `bool` to an integer type is allowed but not recommended. From Slang 202c,
// the compiler always warns, also for `true` and `false` literals; in Slang 2018–2026 the conversion is
// not diagnosed (see allowed.slang). Arithmetic operators on `bool` operands convert the operands to an
// integer type, so they warn too. Bitwise and logical operators on `bool` operands
// produce a `bool` and do not convert.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion"; GitHub issue #14834.)

void takeInt(int x) {}
void takeUInt64(uint64_t x) {}

int returnInt(bool b)
{
    return   b;
//CHECK202C: ^ implicit conversion not recommended
//CHECK202C: ^ implicit conversion from 'bool' to 'int' is not recommended
}

void test(bool a, bool b, bool3 bv, bool2x2 bm)
{
    int8_t i1 = b;
//CHECK202C:    ^ implicit conversion not recommended
//CHECK202C:    ^ implicit conversion from 'bool' to 'int8_t' is not recommended
    int16_t i2 = b;
//CHECK202C:     ^ implicit conversion not recommended
//CHECK202C:     ^ implicit conversion from 'bool' to 'int16_t' is not recommended
    int i3 = b;
//CHECK202C: ^ implicit conversion not recommended
//CHECK202C: ^ implicit conversion from 'bool' to 'int' is not recommended
    int64_t i4 = b;
//CHECK202C:     ^ implicit conversion not recommended
//CHECK202C:     ^ implicit conversion from 'bool' to 'int64_t' is not recommended
    uint8_t i5 = b;
//CHECK202C:     ^ implicit conversion not recommended
//CHECK202C:     ^ implicit conversion from 'bool' to 'uint8_t' is not recommended
    uint16_t i6 = b;
//CHECK202C:      ^ implicit conversion not recommended
//CHECK202C:      ^ implicit conversion from 'bool' to 'uint16_t' is not recommended
    uint i7 = b;
//CHECK202C:  ^ implicit conversion not recommended
//CHECK202C:  ^ implicit conversion from 'bool' to 'uint' is not recommended
    uint64_t i8 = b;
//CHECK202C:      ^ implicit conversion not recommended
//CHECK202C:      ^ implicit conversion from 'bool' to 'uint64_t' is not recommended
    intptr_t i9 = b;
//CHECK2026:      ^ implicit conversion not recommended
//CHECK2026:      ^ implicit conversion from 'bool' to 'intptr_t' is not recommended
//CHECK202C:      ^ implicit conversion not recommended
//CHECK202C:      ^ implicit conversion from 'bool' to 'intptr_t' is not recommended
    uintptr_t i10 = b;
//CHECK2026:        ^ implicit conversion not recommended
//CHECK2026:        ^ implicit conversion from 'bool' to 'uintptr_t' is not recommended
//CHECK202C:        ^ implicit conversion not recommended
//CHECK202C:        ^ implicit conversion from 'bool' to 'uintptr_t' is not recommended
    int i11 = true;
//CHECK202C:  ^^^^ implicit conversion not recommended
//CHECK202C:  ^^^^ implicit conversion from 'bool' to 'int' is not recommended
    i3 = false;
//CHECK: ^^^^^ implicit conversion not recommended
//CHECK: ^^^^^ implicit conversion from 'bool' to 'int' is not recommended
    i3 += b;
//CHECK:  ^ implicit conversion not recommended
//CHECK:  ^ implicit conversion from 'bool' to 'int' is not recommended
    takeInt(b);
//CHECK202C:^ implicit conversion not recommended
//CHECK202C:^ implicit conversion from 'bool' to 'int' is not recommended
    takeUInt64(b);
//CHECK202C:   ^ implicit conversion not recommended
//CHECK202C:   ^ implicit conversion from 'bool' to 'uint64_t' is not recommended
    int2 il = { a, b };
//CHECK202C:    ^ implicit conversion not recommended
//CHECK202C:    ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK202C:       ^ implicit conversion not recommended
//CHECK202C:       ^ implicit conversion from 'bool' to 'int' is not recommended

    int3 v1 = bv;
//CHECK202C:  ^^ implicit conversion not recommended
//CHECK202C:  ^^ implicit conversion from 'vector<bool,3>' to 'vector<int,3>' is not recommended
    uint3 v2 = bv;
//CHECK202C:   ^^ implicit conversion not recommended
//CHECK202C:   ^^ implicit conversion from 'vector<bool,3>' to 'vector<uint,3>' is not recommended
    int3 v3 = b;
//CHECK202C:  ^ implicit conversion not recommended
//CHECK202C:  ^ implicit conversion from 'bool' to 'vector<int,3>' is not recommended
    int2x2 m1 = bm;
//CHECK202C:    ^^ implicit conversion not recommended
//CHECK202C:    ^^ implicit conversion from 'matrix<bool,2,2>' to 'matrix<int,2,2>' is not recommended

    // Arithmetic operators convert their `bool` operands.
    int sum = a + b;
//CHECK202C:  ^ implicit conversion not recommended
//CHECK202C:  ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK202C:      ^ implicit conversion not recommended
//CHECK202C:      ^ implicit conversion from 'bool' to 'int' is not recommended
    int neg = -a;
//CHECK202C:   ^ implicit conversion not recommended
//CHECK202C:   ^ implicit conversion from 'bool' to 'int' is not recommended

    // Bitwise and logical operators on `bool` operands do not convert.
    bool c1 = a & b;
    bool c2 = a | b;
    bool c3 = a ^ b;
    bool c4 = !a;
    bool c5 = a && b;

    // Explicit conversions do not warn.
    int e1 = int(b);
    int e2 = (int)b;
    int e3 = b ? 1 : 0;
}
