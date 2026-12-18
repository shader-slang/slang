//TEST:SIMPLE(diag=CHECK,exit-code=0):

// Implicit conversion from an integer type to `bool` is allowed but not recommended, and the compiler
// always warns, also for literals.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

void takeBool(bool x) {}

bool returnBool(int i)
{
    return i;
//CHECK:   ^ implicit conversion not recommended
//CHECK:   ^ implicit conversion from 'int' to 'bool' is not recommended
}

void test(int8_t i8, int i, uint u, int64_t i64, uint64_t u64, int3 iv, uint3 uv)
{
    bool b1 = i8;
//CHECK:      ^^ implicit conversion not recommended
//CHECK:      ^^ implicit conversion from 'int8_t' to 'bool' is not recommended
    bool b2 = i;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'int' to 'bool' is not recommended
    bool b3 = u;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'uint' to 'bool' is not recommended
    bool b4 = i64;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'int64_t' to 'bool' is not recommended
    bool b5 = u64;
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'uint64_t' to 'bool' is not recommended
    bool b6 = 0;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'int' to 'bool' is not recommended
    bool b7 = 1;
//CHECK:      ^ implicit conversion not recommended
//CHECK:      ^ implicit conversion from 'int' to 'bool' is not recommended
    b1 = 2;
//CHECK: ^ implicit conversion not recommended
//CHECK: ^ implicit conversion from 'int' to 'bool' is not recommended
    takeBool(i);
//CHECK:     ^ implicit conversion not recommended
//CHECK:     ^ implicit conversion from 'int' to 'bool' is not recommended
    bool2 bl = { i, 1 };
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'int' to 'bool' is not recommended
//CHECK:            ^ implicit conversion not recommended
//CHECK:            ^ implicit conversion from 'int' to 'bool' is not recommended

    bool3 v1 = iv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<int,3>' to 'vector<bool,3>' is not recommended
    bool3 v2 = uv;
//CHECK:       ^^ implicit conversion not recommended
//CHECK:       ^^ implicit conversion from 'vector<uint,3>' to 'vector<bool,3>' is not recommended
}
