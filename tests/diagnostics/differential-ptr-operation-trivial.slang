// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -experimental-feature -target spirv

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

Address allocate(Address input) { return Address(input.index + 1); }

struct Context
{
    void operator()(__none_t unused) {}
}

__func_extension __apply(allocate)(DifferentialPtrPair<Address> input)
    -> Tuple<DifferentialPtrPair<Address>, Context>
{
    let result = DifferentialPtrPair<Address>(allocate(input.p), Address(3));
    return makeTuple(result, Context());
}

// Reverse mode can replace its placeholder with __apply. Forward mode needs
// an actual implementation that supplies the tangent address.
[ForwardDifferentiable]
Address wrapper(Address input) { return allocate(input); }

RWStructuredBuffer<uint> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    let input = DifferentialPtrPair<Address>(Address(0), Address(2));
    result[0] = fwd_diff(wrapper)(input).d.index;
}

//CHECK: cannot synthesize a zero tangent for a pointer output
