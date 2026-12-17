// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target spirv

// The old offset idiom asks Slang to derive a backward implementation from
// the primal body. The integer index alone cannot identify the gradient storage.
struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

[Differentiable]
[ForwardDerivative(pairAdvance)]
Address advance(Address a, uint count)
{
    return Address(a.index + count);
}

DifferentialPtrPair<Address> pairAdvance(DifferentialPtrPair<Address> a, uint count)
{
    return DifferentialPtrPair<Address>(advance(a.p, count), advance(a.d, count));
}

RWStructuredBuffer<uint> outputBuffer;

[BackwardDerivative(readBackward)]
float read(Address a) { return float(outputBuffer[a.index]); }

void readBackward(DifferentialPtrPair<Address> a, float seed)
{
    outputBuffer[a.d.index] += uint(seed);
}

[BackwardDifferentiable]
float next(Address a) { return read(advance(a, 1)); }

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    bwd_diff(next)(DifferentialPtrPair<Address>(Address(2), Address(7)), 1.0f);
}

//CHECK: cannot infer the gradient address of a constructed pointer
