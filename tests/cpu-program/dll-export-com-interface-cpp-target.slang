//TEST:SIMPLE(filecheck=CHECK): -target cpp -whole-program -line-directive-mode none

// For `-target cpp`, `lowerComInterfaces` rewrites a `[COM]` interface in a signature to
// `NativeRef<ICounter>`, a raw `ICounter*`, because the target does not count references. A
// `[DllExport]` signature accepts that form as a parameter and a result, and a struct may hold
// one as a field, as `SlangDesc` in `gfx.slang` does, defaulting to a null pointer through
// `__default`. `dll-signature-managed-types.slang` checks the rejected forms, including an
// ordinary interface and a struct holding a reference-counted `[COM]` value.

[COM("9C3F5E2A-4B7D-4E21-9A8B-2F6C1D3E5A70")]
interface ICounter
{
    int next();
}

// CHECK: struct CounterDesc{{[_0-9]*}}
// CHECK-NEXT: {
// CHECK-NEXT: ICounter{{[_0-9]*}}* counter{{[_0-9]*}};
// CHECK-NEXT: int32_t start{{[_0-9]*}};
// CHECK-NEXT: };
struct CounterDesc
{
    NativeRef<ICounter> counter = __default<NativeRef<ICounter>>();
    int start = 0;
}

// CHECK: int32_t advance(ICounter{{[_0-9]*}}*
[DllExport]
export int advance(ICounter counter)
{
    return counter.next();
}

// CHECK: ICounter{{[_0-9]*}}* passThrough(ICounter{{[_0-9]*}}*
[DllExport]
export ICounter passThrough(ICounter counter)
{
    return counter;
}

// CHECK: int32_t readStart(CounterDesc{{[_0-9]*}} *
[DllExport]
export int readStart(CounterDesc* desc)
{
    return desc->start;
}

// CHECK: = CounterDesc_x24init{{[_0-9]*}}(nullptr,
// CHECK: CounterDesc{{[_0-9]*}} makeDesc(int32_t
[DllExport]
export CounterDesc makeDesc(int start)
{
    CounterDesc desc = {};
    desc.start = start;
    return desc;
}
