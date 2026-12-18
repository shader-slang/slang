//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from a floating-point type to a narrower floating-point type is allowed but not
// recommended, and the compiler always warns, also for literals whose value is exactly representable.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

void takeFloat(float x) {}
void takeHalf(half x) {}

float returnFloat(double d)
{
    return d;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'double' to 'float' is not recommended
}

void test(half h, float f, double d, float3 fv, double3 dv, double2x2 dm)
{
    float f1 = d;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'double' to 'float' is not recommended
    half h1 = f;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'float' to 'half' is not recommended
    half h2 = d;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'double' to 'half' is not recommended
    half h3 = 0.5;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'float' to 'half' is not recommended
    float f2 = 1.0l;
//CHECK:       ^^^^ implicit conversion not recommended
//CHECK:       ^^^^ implicit conversion from 'double' to 'float' is not recommended
    f1 = d;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'double' to 'float' is not recommended
    takeFloat(d);
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'double' to 'float' is not recommended
    takeHalf(f);
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'float' to 'half' is not recommended
    float2 fl = { d, 1.0l };
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'double' to 'float' is not recommended
//CHECK:             ^ implicit conversion not recommended
//CHECK:             ^ implicit conversion from 'double' to 'float' is not recommended

    float3 v1 = dv;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'vector<double,3>' to 'vector<float,3>' is not recommended
    half3 v2 = fv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<float,3>' to 'vector<half,3>' is not recommended
    float2x2 m1 = dm;
//CHECK:          ^^ implicit conversion not recommended
//CHECK:          ^^ implicit conversion from 'matrix<double,2,2>' to 'matrix<float,2,2>' is not recommended
}

void takeBFloat16x4(vector<BFloat16, 4> x) {}

// The `BFloat16`, `FloatE4M3` and `FloatE5M2` element types follow the same rules: a conversion
// that loses exponent or fraction bits is narrowing.
void coopElementTypes(
    half4 h4,
    float4 f4,
    double4 d4,
    vector<BFloat16, 4> bv,
    vector<FloatE4M3, 4> e43,
    vector<FloatE5M2, 4> e52)
{
    vector<BFloat16, 4> c1 = f4;
//CHECK:                     ^^ implicit conversion not recommended
//CHECK:                     ^^ implicit conversion from 'vector<float,4>' to 'vector<BFloat16,4>' is not recommended
    vector<BFloat16, 4> c2 = h4;
//CHECK:                     ^^ implicit conversion not recommended
//CHECK:                     ^^ implicit conversion from 'vector<half,4>' to 'vector<BFloat16,4>' is not recommended
    half4 c3 = bv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<BFloat16,4>' to 'vector<half,4>' is not recommended
    vector<FloatE4M3, 4> c4 = bv;
//CHECK:                      ^^ implicit conversion not recommended
//CHECK:                      ^^ implicit conversion from 'vector<BFloat16,4>' to 'vector<FloatE4M3,4>' is not recommended
    vector<FloatE5M2, 4> c5 = e43;
//CHECK:                      ^^^ implicit conversion not recommended
//CHECK:                      ^^^ implicit conversion from 'vector<FloatE4M3,4>' to 'vector<FloatE5M2,4>' is not recommended
    vector<FloatE4M3, 4> c6 = e52;
//CHECK:                      ^^^ implicit conversion not recommended
//CHECK:                      ^^^ implicit conversion from 'vector<FloatE5M2,4>' to 'vector<FloatE4M3,4>' is not recommended
    takeBFloat16x4(d4);
//CHECK:           ^^ implicit conversion not recommended
//CHECK:           ^^ implicit conversion from 'vector<double,4>' to 'vector<BFloat16,4>' is not recommended
}
