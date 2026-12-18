//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from a floating-point type to `bool` is allowed but not recommended, and the
// compiler always warns, also for literals.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

void takeBool(bool x) {}

bool returnBool(float f)
{
    return f;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'float' to 'bool' is not recommended
}

void test(half h, float f, double d, float3 fv)
{
    bool b1 = h;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'half' to 'bool' is not recommended
    bool b2 = f;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'float' to 'bool' is not recommended
    bool b3 = d;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'double' to 'bool' is not recommended
    bool b4 = 0.0;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'float' to 'bool' is not recommended
    b1 = 1.0;
//CHECK: ^^^ implicit conversion not recommended
//CHECK: ^^^ implicit conversion from 'float' to 'bool' is not recommended
    takeBool(f);
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'float' to 'bool' is not recommended
    bool2 bl = { f, 1.0 };
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'float' to 'bool' is not recommended
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'float' to 'bool' is not recommended

    bool3 v1 = fv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<float,3>' to 'vector<bool,3>' is not recommended
}
