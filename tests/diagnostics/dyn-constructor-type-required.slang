//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -std 202c -no-codegen

// In Slang 202c, calling a constructor through an interface name is an error. We check the
// direct name and its alias, both with an existing box argument and with no arguments.
interface IFoo {}
typealias Alias = IFoo;

void rejected(dyn IFoo value)
{
    IFoo();
    IFoo(value);
    Alias();
    Alias(value);
}

//CHECK-NOT: internal error
//CHECK: error[E30324]
//CHECK-SAME: write 'dyn
//CHECK-NOT: internal error
//CHECK: error[E30324]
//CHECK-SAME: write 'dyn
//CHECK-NOT: internal error
//CHECK: error[E30324]
//CHECK-SAME: write 'dyn
//CHECK-NOT: internal error
//CHECK: error[E30324]
//CHECK-SAME: write 'dyn
//CHECK-NOT: internal error
