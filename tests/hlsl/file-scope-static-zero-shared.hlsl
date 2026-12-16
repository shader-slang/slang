//TEST:SIMPLE(filecheck=IR): -no-codegen -dump-ir -g0 -validate-ir
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -profile sm_6_0

// Check how Slang initializes the HLSL static `tree`. In the IR for this initializer,
// each pair of sibling fields should use the same value. The generated HLSL can omit
// the initializer because HLSL already initializes static variables to zero.

// The default value of a leaf contains a single zero.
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

// The left and right subtrees should reuse the same `Pair` even though it contains two leaves.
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
