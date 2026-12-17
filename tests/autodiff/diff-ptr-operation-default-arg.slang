// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

interface IAddress : IDifferentiablePtrType
{
    [DifferentialPtrOperation]
    This shift(uint count);
}

struct Address : IAddress
{
    typealias Differential = Address;
    uint index;

    // Only the primal method has a default. The compiler must supply it in the
    // forwarding witness before calling the paired implementation.
    [DifferentialPtrOperation(pairShift)]
    This shift(uint count, uint stride = 2)
    {
        return Address(index + count * stride);
    }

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

[Differentiable]
T next<T : IAddress>(T address)
{
    return address.shift(1);
}

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0 0.0 0.0 0.0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[BackwardDerivative(loadBackward)]
float load(Address address) { return outputBuffer[address.index]; }

void loadBackward(DifferentialPtrPair<Address> address, float seed)
{
    outputBuffer[address.d.index] += seed;
}

[BackwardDifferentiable]
float readNext(Address address)
{
    return load(next(address));
}

[numthreads(1, 1, 1)]
void computeMain()
{
    let start = DifferentialPtrPair<Address>(Address(0), Address(3));
    let shifted = fwd_diff(next<Address>)(start);
    outputBuffer[0] = float(shifted.p.index);
    outputBuffer[1] = float(shifted.d.index);
    bwd_diff(readNext)(start, 4.0f);

    // CHECK: 2.0
    // CHECK: 5.0
    // CHECK: 3.0
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 4.0
}
