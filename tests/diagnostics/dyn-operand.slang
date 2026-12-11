//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -no-codegen

// An interface can be the operand of `dyn`. A concrete type and an existing box type are
// rejected. In `dyn IFoo & IFoo`, `dyn` binds first, so the conjunction receives a box
// as its left operand.
interface IFoo
{
}
typealias Box = dyn IFoo;
typealias IntegerBox = dyn int;
typealias Reboxed = dyn Box;
typealias ConjunctionWithBox = dyn IFoo & IFoo;

// CHECK-NOT: internal error
// CHECK: error[E30321]
// CHECK-NOT: internal error
// CHECK: error[E30321]
// CHECK-NOT: internal error
// CHECK: error[E30321]
// CHECK-NOT: internal error
