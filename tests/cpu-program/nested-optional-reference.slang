//TEST:EXECUTABLE(targets=cpu+llvm):

// An `Optional<Node>` of a class `Node` and an `Optional<Ptr<int>>` are stored as the reference
// itself, with the null reference as `none`. An `Optional<Optional<Node>>` therefore has to
// store a flag of its own, or `some(none)` would read back as `none`.
//
// Every case below produces `none`, `some(none)` and `some(some(x))` and prints which one it
// reads back. `Node` prints when it is destroyed, and `main` prints the number of objects that
// are alive at the end, which must be zero: the object inside a nested optional is released once.
//
// `tests/language-feature/optional/nested-optional-some-none.slang` covers value types without
// a null value, and interface types.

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

// A reference-counted object that prints its `value` when it is destroyed.
class Node
{
    int value;

    __init(int v)
    {
        value = v;
    }

    __deinit
    {
        printf("  deinit %d\n", value);
    }
}

// Prints which of `none`, `some(none)` and `some(some(value))` `outer` holds, where `value` is
// the value of the node.
void printNode(Optional<Optional<Node>> outer)
{
    if (let inner = outer)
    {
        if (let node = inner)
            printf("  some(some(%d))\n", node.value);
        else
            printf("  some(none)\n");
    }
    else
    {
        printf("  none\n");
    }
}

// Prints which of `none`, `some(none)` and `some(some(value))` `outer` holds, where `value` is
// the `int` that the pointer points to. A pointer that `outer` holds must be valid.
void printPointer(Optional<Optional<Ptr<int>>> outer)
{
    if (let inner = outer)
    {
        if (let pointer = inner)
            printf("  some(some(%d))\n", *pointer);
        else
            printf("  some(none)\n");
    }
    else
    {
        printf("  none\n");
    }
}

// Returns `none`, `some(none)` or `some(some(node))` for a `kind` of 0, 1 or 2, where the value
// of `node` is 5. Returning `inner` converts an `Optional<Node>` to an
// `Optional<Optional<Node>>`, which wraps it.
[noinline]
Optional<Optional<Node>> makeNode(int kind)
{
    if (kind == 0)
        return none;
    Optional<Node> inner = none;
    if (kind == 2)
        inner = new Node(5);
    return inner;
}

// Returns `none`, `some(none)` or `some(some(pointer))` for a `kind` of 0, 1 or 2.
[noinline]
Optional<Optional<Ptr<int>>> makePointer(int kind, Ptr<int> pointer)
{
    if (kind == 0)
        return none;
    Optional<Ptr<int>> inner = none;
    if (kind == 2)
        inner = pointer;
    return inner;
}

// Generic code wraps a `T` the same way when `T` is an optional.
[noinline]
Optional<T> wrap<T>(T value)
{
    return value;
}

// Assigning to a variable releases the object that the variable held.
[noinline]
void testAssign()
{
    Optional<Optional<Node>> slot = none;
    for (int kind = 2; kind >= 0; kind--)
    {
        slot = makeNode(kind);
        printNode(slot);
    }
}

export __extern_cpp int main()
{
    printf("class\n");
    for (int kind = 0; kind < 3; kind++)
        printNode(makeNode(kind));

    printf("pointer\n");
    int target = 8;
    for (int kind = 0; kind < 3; kind++)
        printPointer(makePointer(kind, __getAddress(target)));

    printf("generic\n");
    {
        Optional<Node> noNode = none;
        Optional<Node> someNode = new Node(6);
        printNode(wrap(noNode));
        printNode(wrap(someNode));

        Optional<Ptr<int>> noPointer = none;
        printPointer(wrap(noPointer));
    }

    printf("assign\n");
    testAssign();

    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
