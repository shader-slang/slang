// bool-to-int.slang

// Diagnostic messages related to implicitly converting `bool` to integer types.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):

int takesInt(int value)
{
    return value;
}

int test(bool a, bool b)
{
    int x = a;
//CHECK:    ^ implicit conversion not recommended
//CHECK:    ^ implicit conversion from 'bool' to 'int' is not recommended
    uint y = b;
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'bool' to 'uint' is not recommended
    int8_t i8 = a;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'bool' to 'int8_t' is not recommended
    uint8_t u8 = b;
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'bool' to 'uint8_t' is not recommended
    int64_t i64 = a;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'int64_t' is not recommended
    uintptr_t up = b;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'uintptr_t' is not recommended
    int16_t i16 = a;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'int16_t' is not recommended
    uint16_t u16 = b;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'uint16_t' is not recommended
    uint64_t u64 = a;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'uint64_t' is not recommended
    intptr_t ip = a;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'intptr_t' is not recommended
    int xl = true;
//CHECK:     ^^^^ implicit conversion not recommended
//CHECK:     ^^^^ implicit conversion from 'bool' to 'int' is not recommended
    intptr_t ipl = true;
//CHECK:           ^^^^ implicit conversion not recommended
//CHECK:           ^^^^ implicit conversion from 'bool' to 'intptr_t' is not recommended
    int count = 0;
    count += a;
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'bool' to 'int' is not recommended
    count |= a;
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'bool' to 'int' is not recommended
    int z = 0;
    z = a;
//CHECK:^ implicit conversion not recommended
//CHECK:^ implicit conversion from 'bool' to 'int' is not recommended
    int r = takesInt(a);
//CHECK:             ^ implicit conversion not recommended
//CHECK:             ^ implicit conversion from 'bool' to 'int' is not recommended
    int2 iv = bool2(a, b);
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'vector<bool,2>' to 'vector<int,2>' is not recommended
    int2 iw = int2(a, b);
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:              ^ implicit conversion not recommended
//CHECK:              ^ implicit conversion from 'bool' to 'int' is not recommended
    int2x2 m = bool2x2(a, b, a, b);
//CHECK:              ^ implicit conversion not recommended
//CHECK:              ^ implicit conversion from 'matrix<bool,2,2>' to 'matrix<int,2,2>' is not recommended
    bool2 va = bool2(a, b);
    bool2 vb = bool2(b, a);
    int2 sv = va + vb;
//CHECK:      ^^ implicit conversion not recommended
//CHECK:      ^^ implicit conversion from 'vector<bool,2>' to 'vector<int,2>' is not recommended
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'vector<bool,2>' to 'vector<int,2>' is not recommended
    int sum = a + b;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'int' is not recommended
    int diff = a - b;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
    int prod = a * b;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
    int quot = a / b;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
    int rem = a % b;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'int' is not recommended
    int shl = a << b;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
    int shr = a >> b;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'bool' to 'int' is not recommended
    int mixed = a + 1;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'bool' to 'int' is not recommended
    int neg = -a;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'bool' to 'int' is not recommended
    // `bool` to `float` keeps warning via the pre-existing cost-based branch,
    // not the new type-keyed branch; pinned here as the boundary case.
    float f = a;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'float' is not recommended
    int e1 = int(a);
    int e2 = (int)a;
    int e3 = a ? 1 : 0;
    bool b1 = a & b;
    bool b2 = a | b;
    bool b3 = a ^ b;
    bool b4 = !a;
    bool b5 = ~a;
    return x + (int)y + (int)i8 + (int)u8 + (int)i64 + (int)up + (int)ip + count + r + iv.x +
        m[0][0] + sum + diff + prod + quot + rem + shl + shr + neg + (int)f + e1 + e2 + e3 +
        (int)b1 + (int)b2 + (int)b3 + (int)b4 + (int)b5;
}
