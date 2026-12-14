// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target spirv

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

// A zero tangent cannot stand in for the new gradient address after a mutation.
[TreatAsDifferentiable]
void advance(inout Address a) { a.index++; }

RWStructuredBuffer<uint> result;
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var p = DifferentialPtrPair<Address>(Address(0), Address(2));
    bwd_diff(advance)(p);
    result[0] = p.d.index;
}

//CHECK: cannot synthesize a zero tangent for a pointer output
