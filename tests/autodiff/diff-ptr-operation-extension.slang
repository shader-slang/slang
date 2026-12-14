// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type -xslang -experimental-feature

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

Address advance(Address a, uint count)
{
    return Address(a.index + count);
}

__func_extension ptr_pair(advance)(DifferentialPtrPair<Address> a, uint count)
    -> DifferentialPtrPair<Address>
{
    return DifferentialPtrPair<Address>(advance(a.p, count), advance(a.d, count));
}

// The paired alias of a generic extension must specialize with the caller's T.
T identity<T : IDifferentiablePtrType>(T address) { return address; }

__func_extension<T : IDifferentiablePtrType> ptr_pair(identity<T>)(DifferentialPtrPair<T> address)
    -> DifferentialPtrPair<T>
{
    return address;
}

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0 0.0 0.0 0.0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

float load(Address a) { return outputBuffer[a.index]; }

__func_extension bwd_diff(load)(DifferentialPtrPair<Address> a, float seed) -> void
{
    outputBuffer[a.d.index] += seed;
}

[BackwardDifferentiable]
float readNext(Address a)
{
    return load(identity(advance(a, 1)));
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // The first call advances the pair explicitly and the second runs in the apply pass.
    let start = DifferentialPtrPair<Address>(Address(0), Address(3));
    let second = fwd_diff(advance)(start, 1);
    bwd_diff(readNext)(second, 4.0f);

    // CHECK: 1.0
    // CHECK: 2.0
    // CHECK: 3.0
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 4.0
}
