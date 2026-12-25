//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks structs that hold a list of themselves, directly or with another type between the
// list and the struct, together with the recursive functions that build and walk them. A list
// refers to its elements through a pointer, so such a struct has a finite size, and the
// generated C++ has to declare the struct before the list and define it afterwards.
// `main` prints the number of objects that are still alive at the end, which must be zero.

import slang.collections;

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

// A list of the struct.
struct Tree
{
    int value;
    ArrayList<Tree> children;
}

Tree makeTree(int depth)
{
    var tree = Tree(depth, ArrayList<Tree>());
    if (depth > 0)
    {
        tree.children.append(makeTree(depth - 1));
        tree.children.append(makeTree(depth - 1));
    }
    return tree;
}

int sumTree(Tree tree)
{
    int result = tree.value;
    for (int i = 0; i < tree.children.count; i++)
        result += sumTree(tree.children[i]);
    return result;
}

// A copy of a tree is a value of its own: a change to a child of the copy leaves the tree as
// it was.
int testCopy()
{
    var tree = makeTree(2);
    var copy = tree;
    var child = copy.children[0];
    child.value = 100;
    copy.children[0] = child;
    return sumTree(tree) * 1000 + sumTree(copy);
}

// A list of another struct, which holds the first struct by value.
struct Node
{
    int value;
    ArrayList<Edge> edges;
}

struct Edge
{
    Node target;
    int weight;
}

int weighNode(Node node)
{
    int result = node.value;
    for (int i = 0; i < node.edges.count; i++)
        result += node.edges[i].weight + weighNode(node.edges[i].target);
    return result;
}

int testListOfStructs()
{
    var leaf = Node(1, ArrayList<Edge>());
    var root = Node(10, ArrayList<Edge>());
    var edge = Edge(leaf, 100);
    root.edges.append(edge);
    root.edges.append(edge);
    return weighNode(root);
}

// A list of optional values of the struct.
struct OptionalTree
{
    int value;
    ArrayList<Optional<OptionalTree>> children;
}

int sumOptionalTree(OptionalTree tree)
{
    int result = tree.value;
    for (int i = 0; i < tree.children.count; i++)
    {
        if (let child = tree.children[i])
            result += sumOptionalTree(child);
    }
    return result;
}

int testListOfOptionals()
{
    var leaf = OptionalTree(1, ArrayList<Optional<OptionalTree>>());
    var root = OptionalTree(10, ArrayList<Optional<OptionalTree>>());
    root.children.append(leaf);
    root.children.append(none);
    root.children.append(leaf);
    return sumOptionalTree(root);
}

// A list of fixed-size arrays of the struct.
struct PairTree
{
    int value;
    ArrayList<PairTree[2]> children;
}

int sumPairTree(PairTree tree)
{
    int result = tree.value;
    for (int i = 0; i < tree.children.count; i++)
        result += sumPairTree(tree.children[i][0]) + sumPairTree(tree.children[i][1]);
    return result;
}

int testListOfFixedArrays()
{
    var leaf = PairTree(1, ArrayList<PairTree[2]>());
    var root = PairTree(10, ArrayList<PairTree[2]>());
    PairTree pair[2] = { leaf, leaf };
    root.children.append(pair);
    root.children.append(pair);
    return sumPairTree(root);
}

// A list of tuples that hold the struct.
struct TupleTree
{
    int value;
    ArrayList<Tuple<int, TupleTree>> children;
}

int sumTupleTree(TupleTree tree)
{
    int result = tree.value;
    for (int i = 0; i < tree.children.count; i++)
        result += tree.children[i]._0 + sumTupleTree(tree.children[i]._1);
    return result;
}

int testListOfTuples()
{
    var leaf = TupleTree(1, ArrayList<Tuple<int, TupleTree>>());
    var root = TupleTree(10, ArrayList<Tuple<int, TupleTree>>());
    root.children.append(makeTuple(100, leaf));
    return sumTupleTree(root);
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("list of the struct: %d\n", sumTree(makeTree(3)));
    // CHECK-NEXT: list of the struct: 11
    printf("copy: %d\n", testCopy());
    // CHECK-NEXT: copy: 4103
    printf("list of structs: %d\n", testListOfStructs());
    // CHECK-NEXT: list of structs: 212
    printf("list of optionals: %d\n", testListOfOptionals());
    // CHECK-NEXT: list of optionals: 12
    printf("list of fixed arrays: %d\n", testListOfFixedArrays());
    // CHECK-NEXT: list of fixed arrays: 14
    printf("list of tuples: %d\n", testListOfTuples());
    // CHECK-NEXT: list of tuples: 111
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
