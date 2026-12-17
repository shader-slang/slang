// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive):

// An ordinary forward derivative cannot promise the absence of reverse work.
interface IAddr : IDifferentiablePtrType
{
    [DifferentialPtrOperation]
    This shift(uint n);
}
struct Addr : IAddr
{
    typealias Differential = Addr;
    uint field;
    [ForwardDerivative(pairShift)]
    This shift(uint n) { return this; }
    //CHECK: member 'shift' does not satisfy the required differential pointer operation constraint
    static DifferentialPtrPair<Addr> pairShift(DifferentialPtrPair<Addr> a, uint n) { return a; }
}
