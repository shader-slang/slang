//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std legacy -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2025 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 2026 -no-codegen
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// An interface conjunction can name a generic constraint. The tests below reject forming a box
// over that conjunction, whether requested with `dyn` or by using the alias as a parameter type
// or generic type argument.
interface IFoo
{
}
interface IBar
{
}
typealias Both = IFoo & IBar;

void constrained<T : Both>(T value)
{
}
void implicitBox(Both value)
{
}
void explicitBox(dyn (IFoo & IBar) value)
{
}
struct Holder<T>
{
}
Holder<Both> nestedBox;

// CHECK-NOT: internal error
// CHECK: error[E30325]
// CHECK-NOT: internal error
// CHECK: error[E30325]
// CHECK-NOT: internal error
// CHECK: error[E30325]
// CHECK-NOT: internal error
