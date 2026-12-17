// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive):

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

DifferentialPtrPair<Address> pairShift(DifferentialPtrPair<Address> a) { return a; }

[DifferentialPtrOperation]
//CHECK: provide a paired implementation with [DifferentialPtrOperation(function)]
Address missing(Address a) { return a; }

[DifferentialPtrOperation(pairShift)]
[BackwardDifferentiable]
//CHECK: a pointer operation already supplies the paired implementation for both modes
Address conflict(Address a) { return a; }

[DifferentialPtrOperation(pairShift)]
[TreatAsDifferentiable]
//CHECK: a pointer operation already supplies the paired implementation for both modes
Address trivialConflict(Address a) { return a; }

[DifferentialPtrOperation(pairShift, pairShift)]
//CHECK: wrong number of attribute arguments
Address extraArgument(Address a) { return a; }

[DifferentialPtrOperation(pairShift)]
[ForwardDerivative(pairShift)]
//CHECK: duplicate modifier
Address twoImplementations(Address a) { return a; }

interface IBad
{
    [DifferentialPtrOperation(pairShift)]
    //CHECK: an interface requirement must leave the paired implementation to conforming types
    Address shift(Address a);

    [DifferentialPtrOperation]
    //CHECK: a pointer operation must return or output an IDifferentiablePtrType
    float bad(float a);
}
