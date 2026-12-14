// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -experimental-feature

// The primal and its extension must agree on whether reverse propagation is required.
struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

[BackwardDifferentiable]
Address advance(Address a, uint count)
{
    return a;
}

__func_extension ptr_pair(advance)(DifferentialPtrPair<Address> a, uint count)
    -> DifferentialPtrPair<Address>
{
    return DifferentialPtrPair<Address>(advance(a.p, count), advance(a.d, count));
}

[BackwardDifferentiable]
Address caller(Address a) { return advance(a, 1); }

//CHECK: a pointer operation cannot also provide a backward pass
