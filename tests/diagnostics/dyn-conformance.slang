//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std legacy -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2025 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2026 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// A `Box` value stores a payload and its conformance witness for `IFoo`. Passing the box type
// as `T` fails because `T.get()` requires a witness for `T` itself.
interface IFoo
{
    static int get();
}
typealias Box = dyn IFoo;
int constrained<T : IFoo>()
{
    return T.get();
}

int invalidConformance()
{
    return constrained<Box>();
}

// CHECK-NOT: internal error
// CHECK: error[E38029]
// CHECK-NOT: internal error
// CHECK: type argument 'dyn IFoo' does not conform to the required interface 'IFoo'
// CHECK-NOT: internal error
