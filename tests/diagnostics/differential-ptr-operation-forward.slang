// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -experimental-feature -target spirv

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

Address advance(Address a, uint count)
{
    return Address(a.index + count);
}

__func_extension fwd_diff(advance)(DifferentialPtrPair<Address> a, uint count)
    -> DifferentialPtrPair<Address>
{
    return DifferentialPtrPair<Address>(advance(a.p, count), advance(a.d, count));
}

void shift(inout Address a) { a.index++; }

__func_extension fwd_diff(shift)(inout DifferentialPtrPair<Address> a) -> void
{
    a = fwd_diff(advance)(a, 1);
}

[BackwardDifferentiable]
Address view(Address a)
{
    shift(a);
    return advance(a, 1);
}

//CHECK: missing differential pointer operation or backward pass
//CHECK: missing differential pointer operation or backward pass

RWStructuredBuffer<uint> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    let a = DifferentialPtrPair<Address>(Address(2), Address(7));
    outputBuffer[0] = fwd_diff(advance)(a, 1).d.index;
    bwd_diff(view)(a);
}
