//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from a floating-point type to an integer type is allowed but not recommended,
// and the compiler always warns, also for literals with an integral value.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

void takeInt(int x) {}
void takeInt3(int3 x) {}

int returnInt(float f)
{
    return f;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'float' to 'int' is not recommended
}

void test(half h, float f, double d, float3 fv, float2x2 fm)
{
    int8_t i1 = h;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'half' to 'int8_t' is not recommended
    int i2 = f;
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'float' to 'int' is not recommended
    uint i3 = f;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'float' to 'uint' is not recommended
    int64_t i4 = d;
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'double' to 'int64_t' is not recommended
    uint64_t i5 = d;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'double' to 'uint64_t' is not recommended
    int i6 = 1.0;
//CHECK:     ^^^ implicit conversion not recommended
//CHECK:     ^^^ implicit conversion from 'float' to 'int' is not recommended
    int i7 = 1.5;
//CHECK:     ^^^ implicit conversion not recommended
//CHECK:     ^^^ implicit conversion from 'float' to 'int' is not recommended
    i2 = f;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'float' to 'int' is not recommended
    takeInt(f);
//CHECK:    ^ implicit conversion not recommended
//CHECK:    ^ implicit conversion from 'float' to 'int' is not recommended
    int2 il = { f, 2.0 };
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'float' to 'int' is not recommended
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'float' to 'int' is not recommended

    int3 v1 = fv;
//CHECK:      ^^ implicit conversion not recommended
//CHECK:      ^^ implicit conversion from 'vector<float,3>' to 'vector<int,3>' is not recommended
    takeInt3(fv);
//CHECK:     ^^ implicit conversion not recommended
//CHECK:     ^^ implicit conversion from 'vector<float,3>' to 'vector<int,3>' is not recommended
    int2x2 m1 = fm;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'matrix<float,2,2>' to 'matrix<int,2,2>' is not recommended

    int3 v2 = f;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'float' to 'vector<int,3>' is not recommended
}
