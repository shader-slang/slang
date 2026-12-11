//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std legacy -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2025 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2026 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// Calling a static requirement needs a conforming type to bind `This`. Both calls through
// `IFoo` must fail, including the call to the requirement with a default body.
interface IFoo
{
    static int required();
    static int withDefault()
    {
        return 1;
    }
}

int missingConformance()
{
    return IFoo.required();
}
int missingConcreteThis()
{
    return IFoo.withDefault();
}

// CHECK-NOT: internal error
// CHECK: error[E30323]
// CHECK-NOT: internal error
// CHECK: error[E30323]
// CHECK-NOT: internal error
