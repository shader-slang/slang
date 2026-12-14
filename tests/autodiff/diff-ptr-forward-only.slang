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

__func_extension fwd_diff(advance)(DifferentialPtrPair<Address> a, uint count)
    -> DifferentialPtrPair<Address>
{
    return DifferentialPtrPair<Address>(advance(a.p, count), advance(a.d, count));
}

// A forward-only caller can still use an ordinary custom forward derivative.
// Only callers requiring a backward pass need the explicit pointer operation.
[ForwardDifferentiable]
Address readNext(Address a)
{
    return advance(a, 1);
}

//TEST_INPUT:ubuffer(data=[0.0 0.0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let start = DifferentialPtrPair<Address>(Address(1), Address(3));
    let second = fwd_diff(readNext)(start);
    outputBuffer[0] = float(second.p.index); // CHECK: 2.0
    outputBuffer[1] = float(second.d.index); // CHECK: 4.0
}
