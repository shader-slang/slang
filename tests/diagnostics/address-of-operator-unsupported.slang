// The unary `&` operator is removed from the language: taking an address goes
// through `__getAddress()` (shader-slang/slang#9148). Any use of `&` — on locals
// or struct members alike — reports this error before target-dependent capability
// checking, so the same message is produced on every target; this test pins the
// SPIR-V instance. `__getAddress()` remains the supported way to take an address
// (function-local addresses are supported on CPU/CUDA targets only).

//TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute
//TEST:SIMPLE(diag=CHECK): -target cpp -entry main -stage compute

struct S
{
    uint val;
};

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    RWStructuredBuffer<uint> outBuf;
    uint bits = and_bits(3, 1);
    outBuf[0] = bits;
    uint local = 1;
    uint* p = &local;
//CHECK:      ^ the address-of operator '&' is not supported
//CHECK:      ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
    S s;
    s.val = 2;
    uint* q = &s.val;
//CHECK:      ^ the address-of operator '&' is not supported
//CHECK:      ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
    uint* r = operator&(local);
//CHECK:               ^ the address-of operator '&' is not supported
//CHECK:               ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
    uint* t = operator&<uint>(local);
//CHECK:                     ^ the address-of operator '&' is not supported
//CHECK:                     ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
    uint* u = (operator&)(local);
//CHECK:                 ^ the address-of operator '&' is not supported
//CHECK:                 ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
}

struct A { int v; }
A operator&(A a) { A r; r.v = a.v; return r; }

uint and_bits(uint a, uint b)
{
    // Binary bitwise-AND is unaffected, in both spellings.
    return (a & b) + operator&(b, a);
}

uint use_user_overload()
{
    // A user-declared unary operator& is removed with the name: the declaration stays
    // legal but every call reports the operator error.
    A a; a.v = 1;
    A b = &a;
//CHECK:  ^ the address-of operator '&' is not supported
//CHECK:  ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
    return b.v;
}
