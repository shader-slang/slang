// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

[DifferentialPtrOperation(offsetPair)]
Address offset(Address a, uint count)
{
    return Address(a.index + count);
}

DifferentialPtrPair<Address> offsetPair(DifferentialPtrPair<Address> a, uint count)
{
    // The gradient buffer has twice the stride of the primal buffer.
    return DifferentialPtrPair<Address>(offset(a.p, count), offset(a.d, 2 * count));
}

// Each generated apply function needs to write both addresses back to its caller.
[BackwardDifferentiable]
void getNext(Address source, out Address result)
{
    result = offset(source, 1);
}

[BackwardDifferentiable]
void advance(inout Address a)
{
    a = offset(a, 1);
}

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0], stride=4):name=values
RWStructuredBuffer<float> values;
//TEST_INPUT:ubuffer(data=[0.0 0.0 0.0 0.0 0.0], stride=4):out,name=gradients
RWStructuredBuffer<float> gradients;

[BackwardDerivative(loadBackward)]
float load(Address a) { return values[a.index]; }

void loadBackward(DifferentialPtrPair<Address> a, float seed)
{
    gradients[a.d.index] += seed;
}

[BackwardDifferentiable]
float objective(Address source)
{
    Address a;
    getNext(source, a);
    advance(a);
    let value = load(a);
    return value * value;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // The two offsets read values[2] and accumulate 2 * values[2] into gradients[4].
    bwd_diff(objective)(DifferentialPtrPair<Address>(Address(0), Address(0)), 1.0f);
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 0.0
    // CHECK: 6.0
}
