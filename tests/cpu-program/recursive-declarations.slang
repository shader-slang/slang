//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks structs that refer to themselves through a pointer or an array object, and functions
// that call themselves. The generated C++ has to declare such a struct or function before the
// definition that names it, and to define it after that definition. Each struct below reaches
// itself through a different type between the pointer and the struct.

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

// A pointer to a fixed-size array of the struct.
struct PointerToArray
{
    int value;
    Ptr<PointerToArray[2]> children;
}

int testPointerToArray()
{
    PointerToArray tree;
    tree.value = 3;
    tree.children = nullptr;
    return tree.value * 10 + int(tree.children == nullptr);
}

// A pointer to another struct, which holds the first struct by value.
struct PointerOwner
{
    int value;
    Ptr<PointerTarget> target;
}

struct PointerTarget
{
    PointerOwner owner;
    int extra;
}

int testPointerToStruct()
{
    PointerOwner owner;
    owner.value = 3;
    owner.target = nullptr;
    PointerTarget target;
    target.owner = owner;
    target.extra = 4;
    return target.owner.value * 10 + target.extra + int(owner.target == nullptr);
}

// An array object whose elements are the struct.
struct Tree
{
    int value;
    Optional<RuntimeArrayObject<Tree>> children;
}

Tree makeTree(int depth)
{
    Tree tree;
    tree.value = depth;
    tree.children = none;
    if (depth > 0)
    {
        let children = new RuntimeArrayObject<Tree>(2);
        children[0] = makeTree(depth - 1);
        children[1] = makeTree(depth - 1);
        tree.children = children;
    }
    return tree;
}

int sumTree(Tree tree)
{
    int result = tree.value;
    if (let children = tree.children)
    {
        for (int i = 0; i < children.getCount(); i++)
            result += sumTree(children[i]);
    }
    return result;
}

// An array object whose elements are fixed-size arrays of the struct.
struct PairTree
{
    int value;
    Optional<RuntimeArrayObject<PairTree[2]>> children;
}

int sumPairTree(PairTree tree)
{
    int result = tree.value;
    if (let children = tree.children)
    {
        for (int i = 0; i < children.getCount(); i++)
            result += sumPairTree(children[i][0]) + sumPairTree(children[i][1]);
    }
    return result;
}

int testArrayOfFixedArrays()
{
    PairTree leaf;
    leaf.value = 1;
    leaf.children = none;
    PairTree root;
    root.value = 10;
    let children = new RuntimeArrayObject<PairTree[2]>(2);
    for (int i = 0; i < 2; i++)
    {
        PairTree pair[2] = { leaf, leaf };
        children[i] = pair;
    }
    root.children = children;
    return sumPairTree(root);
}

// An array object whose elements are another struct, which holds the first struct by value.
struct Node
{
    int value;
    Optional<RuntimeArrayObject<Edge>> edges;
}

struct Edge
{
    Node target;
    int weight;
}

int weighNode(Node node)
{
    int result = node.value;
    if (let edges = node.edges)
    {
        for (int i = 0; i < edges.getCount(); i++)
            result += edges[i].weight + weighNode(edges[i].target);
    }
    return result;
}

int testArrayOfStructs()
{
    Node leaf;
    leaf.value = 1;
    leaf.edges = none;
    Edge edge;
    edge.target = leaf;
    edge.weight = 100;
    Node root;
    root.value = 10;
    let edges = new RuntimeArrayObject<Edge>(2);
    edges[0] = edge;
    edges[1] = edge;
    root.edges = edges;
    return weighNode(root);
}

// An array object whose elements are optional values of the struct.
struct OptionalTree
{
    int value;
    Optional<RuntimeArrayObject<Optional<OptionalTree>>> children;
}

int sumOptionalTree(OptionalTree tree)
{
    int result = tree.value;
    if (let children = tree.children)
    {
        for (int i = 0; i < children.getCount(); i++)
        {
            if (let child = children[i])
                result += sumOptionalTree(child);
        }
    }
    return result;
}

int testArrayOfOptionals()
{
    OptionalTree leaf;
    leaf.value = 1;
    leaf.children = none;
    OptionalTree root;
    root.value = 10;
    let children = new RuntimeArrayObject<Optional<OptionalTree>>(3);
    children[0] = leaf;
    children[1] = none;
    children[2] = leaf;
    root.children = children;
    return sumOptionalTree(root);
}

// An array object whose elements are tuples that hold the struct.
struct TupleTree
{
    int value;
    Optional<RuntimeArrayObject<Tuple<int, TupleTree>>> children;
}

int sumTupleTree(TupleTree tree)
{
    int result = tree.value;
    if (let children = tree.children)
    {
        for (int i = 0; i < children.getCount(); i++)
            result += children[i]._0 + sumTupleTree(children[i]._1);
    }
    return result;
}

int testArrayOfTuples()
{
    TupleTree leaf;
    leaf.value = 1;
    leaf.children = none;
    TupleTree root;
    root.value = 10;
    let children = new RuntimeArrayObject<Tuple<int, TupleTree>>(1);
    children[0] = makeTuple(100, leaf);
    root.children = children;
    return sumTupleTree(root);
}

// A function that calls itself, and two functions that call each other.
int factorial(int n)
{
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);
}

bool isEven(int n)
{
    if (n == 0)
        return true;
    return isOdd(n - 1);
}

bool isOdd(int n)
{
    if (n == 0)
        return false;
    return isEven(n - 1);
}

// A method that calls itself on another object of its class.
class Link
{
    Optional<Link> next;

    __init(Optional<Link> n) { next = n; }

    int getLength()
    {
        if (let n = next)
            return 1 + n.getLength();
        return 1;
    }
}

int testMethod()
{
    let chain = new Link(new Link(new Link(none)));
    return chain.getLength();
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("pointer to array: %d\n", testPointerToArray());
    // CHECK-NEXT: pointer to array: 31
    printf("pointer to struct: %d\n", testPointerToStruct());
    // CHECK-NEXT: pointer to struct: 35
    printf("array of the struct: %d\n", sumTree(makeTree(3)));
    // CHECK-NEXT: array of the struct: 11
    printf("array of fixed arrays: %d\n", testArrayOfFixedArrays());
    // CHECK-NEXT: array of fixed arrays: 14
    printf("array of structs: %d\n", testArrayOfStructs());
    // CHECK-NEXT: array of structs: 212
    printf("array of optionals: %d\n", testArrayOfOptionals());
    // CHECK-NEXT: array of optionals: 12
    printf("array of tuples: %d\n", testArrayOfTuples());
    // CHECK-NEXT: array of tuples: 111
    printf("factorial: %d\n", factorial(5));
    // CHECK-NEXT: factorial: 120
    printf("even and odd: %d %d\n", int(isEven(10)), int(isOdd(10)));
    // CHECK-NEXT: even and odd: 1 0
    printf("method: %d\n", testMethod());
    // CHECK-NEXT: method: 3
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
