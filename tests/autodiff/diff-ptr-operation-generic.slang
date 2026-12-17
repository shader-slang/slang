// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// A view uses contiguous primal values and strided gradients. Both forward differentiation and
// the apply pass of a generic caller must use the address operation supplied by the witness.
interface IIndex : IDifferentiablePtrType
{
    uint getIndex();
}

interface IAddress : IIndex
{
    [DifferentialPtrOperation]
    This offset(uint count);
}

struct GradientAddress : IIndex
{
    typealias Differential = GradientAddress;

    uint index;
    uint stride;

    uint getIndex() { return index; }
}

struct Address : IAddress
{
    typealias Differential = GradientAddress;

    uint index;

    uint getIndex() { return index; }

    [DifferentialPtrOperation(offsetPair)]
    This offset(uint count) { return Address(index + count); }

    static DifferentialPtrPair<This> offsetPair(DifferentialPtrPair<This> self, uint count)
    {
        let d = self.d;
        return DifferentialPtrPair<This>(
            self.p.offset(count),
            GradientAddress(d.index + count * d.stride, d.stride));
    }
}

//TEST_INPUT:ubuffer(data=[1.0 5.0], stride=4):name=values
RWStructuredBuffer<float> values;
//TEST_INPUT:ubuffer(data=[0.0 0.0 8.0], stride=4):name=gradients
RWStructuredBuffer<float> gradients;
//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0], stride=4):out,name=result
RWStructuredBuffer<float> result;

[BackwardDerivative(loadBackward)]
float load<A : IIndex>(A address) where A.Differential : IIndex
{
    return values[address.getIndex()];
}

void loadBackward<A : IIndex>(DifferentialPtrPair<A> address, float seed)
    where A.Differential : IIndex
{
    gradients[address.d.getIndex()] += seed;
}

[BackwardDifferentiable]
A nextAddress<A : IAddress>(A address)
{
    return address.offset(1);
}

[BackwardDifferentiable]
float scaledLoad<A : IAddress>(A address, float scale) where A.Differential : IIndex
{
    return scale * load(nextAddress(address));
}

[numthreads(1, 1, 1)]
void computeMain()
{
    let start = DifferentialPtrPair<Address>(Address(0), GradientAddress(0, 2));
    let shifted = fwd_diff(Address::offset)(start, 1);
    result[0] = float(shifted.p.index); // CHECK: 1.0
    result[1] = float(shifted.d.index); // CHECK: 2.0

    var scale = diffPair(3.0f);
    bwd_diff(scaledLoad<Address>)(start, scale, 2.0f);
    result[2] = scale.d;      // CHECK: 10.0
    result[3] = gradients[0]; // CHECK: 0.0
    result[4] = gradients[1]; // CHECK: 0.0
    result[5] = gradients[2]; // CHECK: 14.0
}
