// Implicit pointer conversions between incompatible types are rejected.
// All four directions are tested per reviewer feedback:
// 1. Ptr<struct> -> Ptr<interface>  (memory layout mismatch)
// 2. Ptr<interface> -> Ptr<struct>  (memory layout mismatch)
// 3. Ptr<struct> -> Ptr<struct>    (no struct inheritance in Slang)
// 4. Ptr<interface supertype> -> Ptr<interface subtype> (narrowing)

//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target spirv

interface IBase
{
    int getVal();
}

interface IDerived : IBase
{
    int getExtra();
}

struct Foo : IDerived
{
    int val;
    int getVal() { return val; }
    int getExtra() { return val + 1; }
}

struct Bar
{
    int val;
}

RWStructuredBuffer<int> outputBuffer;

static Foo gFoo;
static Bar gBar;

[numthreads(1, 1, 1)]
void computeMain()
{
    // The pointer operands are taken with `__getAddress` (the `&` operator is removed
    // from the language); the pointees are globals so the address is legal on this target.
    Foo* pf = __getAddress(gFoo);

    // 1. Ptr<struct> -> Ptr<interface>: rejected (layout mismatch)
    IBase* ip = pf;
//CHECK:        ^^ type mismatch in expression
//CHECK:        ^^ expected an expression of type 'Ptr<IBase, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>', got 'Ptr<Foo, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>'
//CHECK:        ^^ not bit equivalent

    // 2. Ptr<interface> -> Ptr<struct>: rejected
    Foo* pf2 = ip;
//CHECK:       ^^ type mismatch in expression
//CHECK:       ^^ expected an expression of type 'Ptr<Foo, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>', got 'Ptr<IBase, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>'

    // 3. Ptr<struct> -> Ptr<another struct>: rejected (no struct inheritance)
    Foo* pf3 = __getAddress(gBar);
//CHECK:       ^^^^^^^^^^^^ type mismatch in expression
//CHECK:       ^^^^^^^^^^^^ expected an expression of type 'Ptr<Foo, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>', got 'Ptr<Bar, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>'

    // 4. Ptr<interface supertype> -> Ptr<interface subtype>: rejected (narrowing)
    IDerived* dp = ip;
//CHECK:           ^^ type mismatch in expression
//CHECK:           ^^ expected an expression of type 'Ptr<IDerived, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>', got 'Ptr<IBase, Access.ReadWrite, AddressSpace.Device, DefaultDataLayout>'
}
