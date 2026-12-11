// Pointer types break dependency cycles for dynamic dispatch.
//
// A struct conforming to an interface may contain a pointer to that interface
// without creating a circular dependency, because pointers have fixed size and
// do not embed the pointee inline.

//TEST:SIMPLE(filecheck=CHECK): -target spirv
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3000: unrecognized identifier 'Ptr'
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target hlsl
//TEST:SIMPLE(filecheck=CHECK): -target glsl
//TEST:SIMPLE(filecheck=CHECK): -target cuda
//TEST:SIMPLE(filecheck=CHECK): -target cpp
//TEST:SIMPLE(filecheck=CHECK): -target metal
// TODO: Remove `no-downstream-validation` when the WGSL output is valid.
// A pointer field emits `ptr<, T>` without an address space.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target wgsl

[anyValueSize(16)]
interface INode
{
    float get();
}

struct PtrNode : INode
{
    INode* child;
    float get() { return 0; }
}

struct LeafNode : INode
{
    float value;
    float get() { return value; }
}

INode createPtrNode()
{
    PtrNode p;
    return p;
}

INode createLeaf()
{
    LeafNode leaf;
    leaf.value = 42.0;
    return leaf;
}

RWStructuredBuffer<float> outputBuffer;

// CHECK-NOT: error[E
[numthreads(1, 1, 1)]
void computeMain()
{
    INode n = createPtrNode();
    INode m = createLeaf();
    outputBuffer[0] = n.get() + m.get();
}
