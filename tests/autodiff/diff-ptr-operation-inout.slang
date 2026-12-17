// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;

    [mutating]
    [DifferentialPtrOperation(pairShift)]
    void shift(no_diff float count)
    {
        index += uint(count);
    }

    static void pairShift(inout DifferentialPtrPair<Address> address, float count)
    {
        var p = address.p;
        var d = address.d;
        p.shift(count);
        d.shift(count);
        address = DifferentialPtrPair<Address>(p, d);
    }
}

[DifferentialPtrOperation(pairCopy)]
void copyAddress(Address source, out Address result)
{
    result = source;
}

void pairCopy(DifferentialPtrPair<Address> source, out DifferentialPtrPair<Address> result)
{
    result = source;
}

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0 0.0 0.0 0.0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[BackwardDerivative(loadBackward)]
float load(Address a) { return outputBuffer[a.index]; }

void loadBackward(DifferentialPtrPair<Address> a, float seed)
{
    outputBuffer[a.d.index] += seed;
}

[BackwardDifferentiable]
float readNext(Address a)
{
    Address next;
    copyAddress(a, next);
    next.shift(1.0f);
    return load(next);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // The first call advances the pair explicitly and the second runs in the apply pass.
    let start = DifferentialPtrPair<Address>(Address(0), Address(3));
    var second = start;
    fwd_diff(Address::shift)(second, 1.0f);
    bwd_diff(readNext)(second, 4.0f);

    // CHECK: 1.0
    // CHECK: 2.0
    // CHECK: 3.0
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 4.0
}
