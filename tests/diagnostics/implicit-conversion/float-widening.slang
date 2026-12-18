//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from a floating-point type to a wider floating-point type is allowed. The
// compiler is silent, except for conversions to `double` in operator operands and invocation arguments
// (including initializer calls and initializer lists), where the conversion may cause an unintended
// performance issue. `half` to `float` is not diagnosed. `float` literals are exempt, but `half`
// literals and other compile-time constants are not.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion"; GitHub issue #12930.)

void takeFloat(float x) {}
void takeDouble(double x) {}
void takeFloat3(float3 x) {}
void takeDouble3(double3 x) {}
void takeDouble2x2(double2x2 x) {}
void takeDouble4(double4 x) {}

static const float kOne = 1.0f;

struct S
{
    double d;
    __init(double x) { d = x; }
}


double returnDouble(float f)
{
    return f;
}

float returnFloat(half h)
{
    return h;
}

void test(half h, float f, half3 hv, float3 fv, float2x2 fm, vector<BFloat16, 4> bv)
{
    // Not a function-call argument: no diagnostic.
    float w1 = h;
    double w2 = h;
    double w3 = f;
    w3 = f;
    float3 w4 = hv;
    double3 w5 = fv;
    double2x2 w6 = fm;
    double3 w7 = f;

    // Function-call arguments.
    takeFloat(h);
    takeDouble(h);
//CHECK:       ^ implicit float-to-double conversion
//CHECK:       ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble(f);
//CHECK:       ^ implicit float-to-double conversion
//CHECK:       ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble(f * 2.0f);
//CHECK:         ^ implicit float-to-double conversion
//CHECK:         ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.

    // Vector and matrix arguments, and scalar-to-vector arguments.
    takeFloat3(hv);
    takeDouble4(bv);
//CHECK:        ^^ implicit float-to-double conversion
//CHECK:        ^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble3(fv);
//CHECK:        ^^ implicit float-to-double conversion
//CHECK:        ^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble2x2(fm);
//CHECK:          ^^ implicit float-to-double conversion
//CHECK:          ^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble3(f);
//CHECK:        ^ implicit float-to-double conversion
//CHECK:        ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.

    // Initializer calls
    double2 i1 = double2(f, f);
//CHECK:                 ^ implicit float-to-double conversion
//CHECK:                 ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
//CHECK:                    ^ implicit float-to-double conversion
//CHECK:                    ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    double2 i2 = { f, f };
//CHECK:           ^ implicit float-to-double conversion
//CHECK:           ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
//CHECK:              ^ implicit float-to-double conversion
//CHECK:              ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    // A single-argument call `T(x)` to a type is an explicit cast, the same as `(T)x`: no diagnostic.
    double3 i3 = double3(f);
    float2 i4 = float2(h, h);

    // TODO: this should trigger a diagnostic but it doesn't (#15309)
    S i5 = S(f);

    S i6 = { f };
//CHECK:     ^ implicit float-to-double conversion
//CHECK:     ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.

    // `float` literals are exempt, `half` literals are not.
    takeDouble(1.0h);
//CHECK:       ^^^^ implicit float-to-double conversion
//CHECK:       ^^^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    takeDouble(1.0);
    takeDouble(-1.0f);
    takeDouble3(1.0f);
}

void operands(half h, float f, double d, half3 hv, float3 fv, double3 dv)
{
    // Operator operands converting to `double` warn.
    double o1 = d * f;
//CHECK:            ^ implicit float-to-double conversion
//CHECK:            ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    double o2 = h + d;
//CHECK:        ^ implicit float-to-double conversion
//CHECK:        ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    bool o3 = d < f;
//CHECK:          ^ implicit float-to-double conversion
//CHECK:          ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    double3 o4 = dv * fv;
//CHECK:              ^^ implicit float-to-double conversion
//CHECK:              ^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
    d += f;
//CHECK: ^ implicit float-to-double conversion
//CHECK: ^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.

    // A `half` literal operand is not exempt.
    double o8 = d * 2.0h;
//CHECK:            ^^^^ implicit float-to-double conversion
//CHECK:            ^^^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.

    // `half` to `float` operands and `float` literals are not diagnosed.
    float o5 = f * h;
    float3 o6 = fv + hv;
    double o7 = d * 2.0f;
}

void constants()
{
    // Only `float` literals are exempt; a non-literal compile-time constant warns.
    takeDouble(kOne);
//CHECK:       ^^^^ implicit float-to-double conversion
//CHECK:       ^^^^ implicit float-to-double conversion may cause unexpected performance issues, use explicit cast if intended.
}
