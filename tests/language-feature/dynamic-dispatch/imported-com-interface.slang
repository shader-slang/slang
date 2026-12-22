//TEST:SIMPLE(filecheck=CHECK):-target host-cpp -stage compute -entry computeMain

// An interface owned by another module is lowered as a declaration and filled in
// by `prelinkIR`. That declaration carries almost none of the decorations the
// full definition has, because the definition arrives before anything reads it --
// with one exception. `visitInheritanceDecl` reads `IRComInterfaceDecoration` off
// the interface while lowering the witness table for the conformance below, and
// that happens *before* prelink runs. A declaration without it silently takes the
// wrong branch and the witness table is not kept alive.
//
// The emitted GUID is the observable end of that chain, and the chain is shorter
// than it looks. Deleting the reproduction does not merely drop a GUID from an
// otherwise-correct interface: `visitInheritanceDecl` decides the *shape* of the
// lowered conformance from that decoration, so without it `Impl` is lowered as a
// plain `RefObject` rather than a COM object. The emitted C++ then loses the
// `IComService` interface struct, `SLANG_COM_OBJECT_IUNKNOWN_ALL`, `getInterface`
// and the virtual `query` override along with the GUID -- verified by removing
// the reproduction and recompiling this file.

import "imported-com-interface-lib";

class Impl : IComService
{
    __init() {}

    float query(float x) { return x * 3.0; }
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    IComService s = new Impl();
    outputBuffer[0] = s.query(2.0);
}

// The GUID from the imported module, reproduced on the borrowed declaration.
//CHECK: SLANG_COM_INTERFACE(0x00000000, 0x0000, 0x0000, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xAB })
