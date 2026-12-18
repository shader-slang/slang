//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from an integer type to `half` is allowed but not recommended. The compiler warns
// unless compile-time evaluation proves that the value is unchanged by the conversion.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion"; GitHub issue #12979.)

static const int kExact = 4096;   // 2^12, exactly representable in `half`
static const int kInexact = 4097; // 2^12 + 1, rounds in `half`

void takeHalf(half x) {}

half returnHalf(int i)
{
    return i;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'int' to 'half' is not recommended
}

void nonConstantSources(int8_t i8, uint16_t u16, int i, uint64_t u64, int3 iv)
{
    half h1 = i8;
//CHECK:      ^^ implicit conversion not recommended
//CHECK:      ^^ implicit conversion from 'int8_t' to 'half' is not recommended
    half h2 = u16;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'uint16_t' to 'half' is not recommended
    half h3 = i;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'int' to 'half' is not recommended
    half h4 = u64;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'uint64_t' to 'half' is not recommended
    h1 = i;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'int' to 'half' is not recommended
    takeHalf(i);
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'int' to 'half' is not recommended
    half2 hl = { i, i8 };
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'int' to 'half' is not recommended
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'int8_t' to 'half' is not recommended

    half3 v1 = iv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<int,3>' to 'vector<half,3>' is not recommended
    half3 v2 = i;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'int' to 'vector<half,3>' is not recommended
}

void constantSources()
{
    // Values that compile-time evaluation proves exact: no diagnostic.
    half c1 = 0;
    half c2 = -1;
    half c3 = 2048;
    half c4 = 2050;
    half c5 = 4096;
    half c6 = 8192;
    half c7 = 65504;
    half c8 = -65504;
    half c9 = 1 + 2;
    half c10 = kExact;
    takeHalf(2);
    half3 c11 = 1;

    // Values that change in the conversion.
    half c12 = 2049;
//CHECK:       ^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:       ^^^^ value '2049' (type: 'int') changes in implicit conversion to 'half', converted to '2048.0'
    half c13 = -2049;
//CHECK:        ^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^ value '-2049' (type: 'int') changes in implicit conversion to 'half', converted to '-2048.0'
    half c14 = 4097;
//CHECK:       ^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:       ^^^^ value '4097' (type: 'int') changes in implicit conversion to 'half', converted to '4096.0'
    half c15 = 65505;
//CHECK:       ^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:       ^^^^^ value '65505' (type: 'int') changes in implicit conversion to 'half', converted to '65504.0'
    half c16 = 1000 + 1049;
//CHECK:            ^ precision loss in implicit conversion to a floating-point type
//CHECK:            ^ value '2049' (type: 'int') changes in implicit conversion to 'half', converted to '2048.0'
    half c17 = kInexact;
//CHECK:       ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:       ^^^^^^^^ value '4097' (type: 'int') changes in implicit conversion to 'half', converted to '4096.0'
    takeHalf(2049);
//CHECK:     ^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:     ^^^^ value '2049' (type: 'int') changes in implicit conversion to 'half', converted to '2048.0'
    half3 c18 = 2049;
//CHECK:        ^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^ value '2049' (type: 'int') changes in implicit conversion to 'half', converted to '2048.0'
}
