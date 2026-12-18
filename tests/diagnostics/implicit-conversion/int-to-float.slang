//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from an integer type to `float` or `double` is allowed but not recommended. The
// compiler warns unless compile-time evaluation proves that the value is unchanged by the conversion.
// In Slang 2018–2026, a non-constant `int` or `uint` converts to `float` without a diagnostic, because
// diagnosing it would be too noisy for existing code; every other integer type, and every conversion to
// `double`, warns. Operator operands follow the same rules as other conversions.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

static const int kExact = 16777216;   // 2^24, exactly representable in `float`
static const int kInexact = 16777217; // 2^24 + 1, rounds in `float`

void takeFloat(float x) {}
void takeDouble(double x) {}
void takeFloat3(float3 x) {}

float returnFloat(int i)
{
    return i;
}

double returnDouble(uint u)
{
    return u;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'uint' to 'double' is not recommended
}

void nonConstantSources(
    int8_t i8,
    int16_t i16,
    int i,
    int64_t i64,
    uint8_t u8,
    uint16_t u16,
    uint u,
    uint64_t u64,
    int3 iv,
    uint3 uv,
    int2x2 im)
{
    // Every integer type, including those whose whole value range fits in the mantissa.
    float f1 = i8;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'int8_t' to 'float' is not recommended
    float f2 = i16;
//CHECK:       ^^^ implicit conversion not recommended
//CHECK:       ^^^ implicit conversion from 'int16_t' to 'float' is not recommended
    float f3 = i;
    float f4 = i64;
//CHECK:       ^^^ implicit conversion not recommended
//CHECK:       ^^^ implicit conversion from 'int64_t' to 'float' is not recommended
    float f5 = u8;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'uint8_t' to 'float' is not recommended
    float f6 = u16;
//CHECK:       ^^^ implicit conversion not recommended
//CHECK:       ^^^ implicit conversion from 'uint16_t' to 'float' is not recommended
    float f7 = u;
    float f8 = u64;
//CHECK:       ^^^ implicit conversion not recommended
//CHECK:       ^^^ implicit conversion from 'uint64_t' to 'float' is not recommended

    double d1 = i8;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'int8_t' to 'double' is not recommended
    double d2 = i;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'int' to 'double' is not recommended
    double d3 = i64;
//CHECK:        ^^^ implicit conversion not recommended
//CHECK:        ^^^ implicit conversion from 'int64_t' to 'double' is not recommended
    double d4 = u;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'uint' to 'double' is not recommended
    double d5 = u64;
//CHECK:        ^^^ implicit conversion not recommended
//CHECK:        ^^^ implicit conversion from 'uint64_t' to 'double' is not recommended

    // Assignment, function argument, and initializer list.
    f1 = i;
    takeFloat(i);
    takeDouble(u);
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'uint' to 'double' is not recommended
    float2 fl = { i, u };

    // Vector and matrix conversions follow the element type conversion.
    float3 v1 = iv;
    double3 v2 = uv;
//CHECK:         ^^ implicit conversion not recommended
//CHECK:         ^^ implicit conversion from 'vector<uint,3>' to 'vector<double,3>' is not recommended
    takeFloat3(iv);
    float2x2 m1 = im;

    // Scalar to vector and scalar to matrix with an element type conversion.
    float3 v3 = i;
    takeFloat3(i);
    float2x2 m2 = i;
}

void operands(float f, double d, int i, uint u, int16_t i16, uint8_t u8)
{
    // `int` and `uint` operands convert to `float` without a diagnostic.
    float o1 = f * i;
    float o2 = u + f;

    // Other integer operand types, and conversions to `double`, warn.
    float o3 = f * i16;
//CHECK:           ^^^ implicit conversion not recommended
//CHECK:           ^^^ implicit conversion from 'int16_t' to 'float' is not recommended
    float o4 = u8 - f;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'uint8_t' to 'float' is not recommended
    double o5 = d * i;
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'int' to 'double' is not recommended
    bool o6 = d < u;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'uint' to 'double' is not recommended
}

void constantSources()
{
    // Values that compile-time evaluation proves exact: no diagnostic.
    float f1 = 0;
    float f2 = 1;
    float f3 = -1;
    float f4 = 16777216;
    float f5 = -16777216;
    float f6 = 0x80000000;
    float f7 = 1 + 2;
    float f8 = kExact;
    double d1 = 9007199254740992;
    double d2 = 1;
    takeFloat(2);
    takeDouble(3);
    float3 v1 = 1;
    float2 v2 = { 1, 2 };
    float2x2 m1 = 1;

    // Values that change in the conversion.
    float f9 = 16777217;
//CHECK:       ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:       ^^^^^^^^ value '16777217' (type: 'int') changes in implicit conversion to 'float', converted to '16777216.0'
    float f10 = -16777217;
//CHECK:         ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:         ^^^^^^^^ value '-16777217' (type: 'int') changes in implicit conversion to 'float', converted to '-16777216.0'
    float f11 = 0x7FFFFFFF;
//CHECK:        ^^^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^^^^^^^ value '2147483647' (type: 'int') changes in implicit conversion to 'float', converted to '2147483648.0'
    float f12 = kInexact;
//CHECK:        ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^^^^^ value '16777217' (type: 'int') changes in implicit conversion to 'float', converted to '16777216.0'
    float f13 = 16777216 + 1;
//CHECK:                 ^ precision loss in implicit conversion to a floating-point type
//CHECK:                 ^ value '16777217' (type: 'int') changes in implicit conversion to 'float', converted to '16777216.0'
    double d3 = 9007199254740993;
//CHECK:        ^^^^^^^^^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^^^^^^^^^^^^^ value '9007199254740993' (type: 'int64_t') changes in implicit conversion to 'double', converted to '9007199254740992.0'
    takeFloat(16777217);
//CHECK:      ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:      ^^^^^^^^ value '16777217' (type: 'int') changes in implicit conversion to 'float', converted to '16777216.0'
    float3 v3 = 16777217;
//CHECK:        ^^^^^^^^ precision loss in implicit conversion to a floating-point type
//CHECK:        ^^^^^^^^ value '16777217' (type: 'int') changes in implicit conversion to 'float', converted to '16777216.0'
}
