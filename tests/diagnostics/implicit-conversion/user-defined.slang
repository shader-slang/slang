//TEST:SIMPLE(diag=CHECK,exit-code=0):

// The language reference rules cover implicit conversions between builtin scalar, vector and matrix
// types. Any other implicit conversion, such as one declared with `__implicit_conversion`, is
// diagnosed when its declared cost is `kConversionCost_Default` (500) or more.

struct Cheap
{
    int v;
    __implicit_conversion(100)
    __init(int x) { v = x; }
}

struct AlmostAtDefault
{
    int v;
    __implicit_conversion(499)
    __init(int x) { v = x; }
}

struct AtDefault
{
    int v;
    __implicit_conversion(500)
    __init(int x) { v = x; }
}

struct Costly
{
    int v;
    __implicit_conversion(900)
    __init(int x) { v = x; }

    __implicit_conversion(900)
    __init(Cheap c) { v = c.v; }
}

void takeCheap(Cheap c) {}
void takeCostly(Costly c) {}

void test(int i, Cheap ch)
{
    // Below the threshold: no diagnostic.
    Cheap a1 = i;
    takeCheap(i);
    AlmostAtDefault a2 = i;

    // At or above the threshold.
    AtDefault b1 = i;
//CHECK:           ^ implicit conversion not recommended
//CHECK:           ^ implicit conversion from 'int' to 'AtDefault' is not recommended
    Costly b2 = i;
//CHECK:        ^ implicit conversion not recommended
//CHECK:        ^ implicit conversion from 'int' to 'Costly' is not recommended
    takeCostly(i);
//CHECK:       ^ implicit conversion not recommended
//CHECK:       ^ implicit conversion from 'int' to 'Costly' is not recommended
    Costly b3 = ch;
//CHECK:        ^^ implicit conversion not recommended
//CHECK:        ^^ implicit conversion from 'Cheap' to 'Costly' is not recommended
}
