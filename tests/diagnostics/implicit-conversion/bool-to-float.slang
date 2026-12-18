//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from `bool` to a floating-point type is allowed but not recommended, and the
// compiler always warns, also for `true` and `false` literals.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

void takeFloat(float x) {}

float returnFloat(bool b)
{
    return b;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'bool' to 'float' is not recommended
}

void test(bool b, bool3 bv, bool2x2 bm)
{
    half h = b;
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'bool' to 'half' is not recommended
    float f = b;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'float' is not recommended
    double d = b;
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'bool' to 'double' is not recommended
    float lit = true;
//CHECK:        ^^^^ implicit conversion not recommended
//CHECK:        ^^^^ implicit conversion from 'bool' to 'float' is not recommended
    f = false;
//CHECK:^^^^^ implicit conversion not recommended
//CHECK:^^^^^ implicit conversion from 'bool' to 'float' is not recommended
    takeFloat(b);
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'bool' to 'float' is not recommended
    float2 fl = { b, true };
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'bool' to 'float' is not recommended
//CHECK:             ^ implicit conversion not recommended
//CHECK:             ^ implicit conversion from 'bool' to 'float' is not recommended

    float3 v1 = bv;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'vector<bool,3>' to 'vector<float,3>' is not recommended
    float3 v2 = b;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'bool' to 'vector<float,3>' is not recommended
}
