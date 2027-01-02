//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu

// The LLVM back end reports a COM interface that inherits from more than one interface. The
// virtual table of a COM interface begins with the virtual table of its one base interface,
// so that a reference to the interface is also a reference to the base interface, and an
// interface with two base interfaces would need two virtual tables.

[COM("5B8E2D17-4A93-4F06-B1C8-7E0A9D3C6F25")]
interface IFirst
{
    int getFirst();
}

[COM("C4D9A6E1-7B25-4380-9F1E-2A5C8B0D7E64")]
interface ISecond
{
    int getSecond();
}

[COM("0E7F3B92-D6A4-4C51-8E3D-9B1A2C4F5D76")]
interface IBoth : IFirst, ISecond
/*CHECK:
          ^^^^^ base interfaces of a COM interface are not supported on this target
          ^^^^^ the COM interface 'IBoth' inherits from more than one interface
*/
{
    int getBoth();
}

class Both : IBoth
{
    int getFirst() { return 1; }
    int getSecond() { return 2; }
    int getBoth() { return 3; }
}

// The base interface of a COM interface has to be a COM interface, whose virtual table begins
// with the functions of `ISlangUnknown`.
interface IPlain
{
    int getPlain();
}

[COM("A91C5E38-2D7B-4F60-8B4E-6C3D0F1A9E52")]
interface IMixed : IPlain
/*CHECK:
          ^^^^^^ base interfaces of a COM interface are not supported on this target
          ^^^^^^ the COM interface 'IMixed' inherits from more than one interface, or from an interface that is not a COM interface
*/
{
    int getMixed();
}

class Mixed : IMixed
{
    int getPlain() { return 4; }
    int getMixed() { return 5; }
}

[DllExport]
export int useMixed(IMixed mixed)
{
    return mixed.getPlain() * 10 + mixed.getMixed();
}

[DllExport]
export IMixed makeMixed()
{
    return new Mixed();
}

[DllExport]
export IBoth makeBoth()
{
    return new Both();
}

[DllExport]
export int useBoth(IBoth both)
{
    return both.getFirst() * 100 + both.getSecond() * 10 + both.getBoth();
}
