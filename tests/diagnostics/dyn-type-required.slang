//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// In Slang 202c, using an interface name without `dyn` as a parameter type, field type, generic
// type argument, or array element type is an error. The parameter case also checks an alias
// because the alias denotes the same interface.
interface IFoo
{
}
typealias Alias = IFoo;

void direct(IFoo value)
{
}
void aliased(Alias value)
{
}
struct Field
{
    IFoo value;
}
struct Holder<T>
{
}
Holder<IFoo> genericArgument;
IFoo arrayValue[2];

// CHECK-NOT: internal error
// CHECK: error[E30324]
// CHECK-NOT: internal error
// CHECK: error[E30324]
// CHECK-NOT: internal error
// CHECK: error[E30324]
// CHECK-NOT: internal error
// CHECK: error[E30324]
// CHECK-NOT: internal error
// CHECK: error[E30324]
// CHECK-NOT: internal error
