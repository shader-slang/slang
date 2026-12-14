//TEST:SIMPLE(diag=CHECK,non-exhaustive):-target spirv

struct MyPtr : IDifferentiablePtrType
{
    typealias Differential = MyPtr;
    uint offset;
}

// This helper has the right paired signature, but an active float would require
// reverse propagation. Reject the declaration even if no caller is differentiated.
[DifferentialPtrOperation(pair_mixed)]
//CHECK: cannot mix differentiable value types with differentiable pointer outputs
float mixedFunc(inout MyPtr ptr, float x)
{
    return x * ptr.offset;
}

DifferentialPair<float> pair_mixed(inout DifferentialPtrPair<MyPtr> ptr, DifferentialPair<float> x)
{
    return diffPair(x.p * ptr.p.offset, x.d * ptr.p.offset);
}
