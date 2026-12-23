//TEST:SIMPLE(filecheck=IR): -no-codegen -dump-ir -g0 -validate-ir
//TEST:SIMPLE(filecheck=IR): -no-codegen -dump-ir -g0 -validate-ir -zero-initialize
//TEST:SIMPLE_EX(filecheck=IR): -lang slang tests/hlsl/file-scope-static-zero-shared.hlsl -no-codegen -dump-ir -g0 -validate-ir -zero-initialize
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -profile sm_6_0

// With `-zero-initialize`, the compiler also initializes the fields of each struct.
// We still expect one `makeStruct` per distinct type, just as in HLSL without the flag.
// Each parent reuses the same value for both children. HLSL implicitly initializes statics
// to zero, so the emitted declaration needs no initializer.

// The zero in this field is the first operand we look for in the IR.
struct Leaf
{
    uint value;
};

// Both fields should use the same `makeStruct` result for the leaf.
struct Pair
{
    Leaf first;
    Leaf second;
};

// We expect both subtrees to reuse the same `Pair` value.
struct Tree
{
    Pair left;
    Pair right;
};

static Tree tree;

// IR: global_var %tree
// IR: [[LEAF:%[0-9]+]]{{.*}}= makeStruct(0 : UInt)
// IR-NEXT: [[PAIR:%[0-9]+]]{{.*}}= makeStruct([[LEAF]], [[LEAF]])
// IR-NEXT: = makeStruct([[PAIR]], [[PAIR]])

// HLSL: static Tree{{.*}} tree_{{[0-9]+}};

RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void main()
{
    result[0] = tree.left.first.value + tree.right.second.value;
}
