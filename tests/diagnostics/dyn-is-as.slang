//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std legacy -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2025 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2026 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// Both operators reject box and conjunction targets, whether written directly or through an
// alias. When the left operand names a type, there is no value to open. The last three cases
// check the diagnostics for trying to test those types directly.
interface IFoo
{
}
interface IBar
{
}
struct Foo : IFoo
{
}
typealias Box = dyn IFoo;
typealias Both = IFoo & IBar;

void check(Foo value)
{
    let explicitBoxTest = value is dyn IFoo;
    let explicitBoxCast = value as dyn IFoo;
    let boxAliasTest = value is Box;
    let boxAliasCast = value as Box;
    let conjunctionAliasTest = value is Both;
    let conjunctionAliasCast = value as Both;
    let explicitConjunctionTest = value is (IFoo & IBar);
    let explicitConjunctionCast = value as (IFoo & IBar);
    let boxConformanceTest = Box is IFoo;
    let boxTypeComparison = Box is Foo;
    let interfaceTypeComparison = IFoo is Foo;
}

// CHECK-NOT: internal error
// CHECK: error[E30322]
// CHECK-NOT: internal error
// CHECK: error[E30322]
// CHECK-NOT: internal error
// CHECK: error[E30322]
// CHECK-NOT: internal error
// CHECK: error[E30322]
// CHECK-NOT: internal error
// CHECK: error[E30326]
// CHECK-NOT: internal error
// CHECK: error[E30326]
// CHECK-NOT: internal error
// CHECK: error[E30326]
// CHECK-NOT: internal error
// CHECK: error[E30326]
// CHECK-NOT: internal error
// CHECK: error[E30301]
// CHECK-NOT: internal error
// CHECK: error[E30304]
// CHECK-NOT: internal error
// CHECK: error[E30300]
// CHECK-NOT: internal error
