//TEST:SIMPLE(filecheck=IR): -no-codegen -dump-ir -g0 -validate-ir
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -profile sm_6_0

// A leaf needs one zero value even when several fields have this type.
struct Leaf
{
    uint value;
};

// Each level doubles the number of leaves. Without sharing, lowering emits a
// separate makeStruct for every leaf even though the initializer has no side effects.
struct Pair
{
    Leaf first;
    Leaf second;
};

// Check that the next level reuses the entire pair as well.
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

// HLSL supplies the same zero value even when the struct contains no arrays.
// HLSL: static Tree{{.*}} tree_{{[0-9]+}};

RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void main()
{
    result[0] = tree.left.first.value + tree.right.second.value;
}
