// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive):

interface IAddress : IDifferentiablePtrType
{
    [DifferentialPtrOperation]
    This shift(uint count);
}

struct Address : IAddress
{
    typealias Differential = Address;
    uint index;

    // A generated forwarding method must preserve the requirement when it
    // supplies the default stride. A forward derivative alone cannot do that.
    [ForwardDerivative(pairShift)]
    This shift(uint count, uint stride = 2) { return Address(index + count * stride); }
    //CHECK: member 'shift' does not satisfy the required differential pointer operation constraint

    static DifferentialPtrPair<This> pairShift(
        DifferentialPtrPair<This> self,
        uint count,
        uint stride)
    {
        return DifferentialPtrPair<This>(
            self.p.shift(count, stride),
            self.d.shift(count, stride));
    }
}
