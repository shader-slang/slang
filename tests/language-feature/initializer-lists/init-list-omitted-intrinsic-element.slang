//TEST:INTERPRET(filecheck=CHECK):

// An element that an initializer list leaves out takes the default value of its type. For a type
// that the core module declares as a `struct` and the IR represents with an opcode of its own,
// such as `Optional<T>`, that default is the one `IRBuilder::emitDefaultConstruct` builds: `none`
// for `Optional<T>`, and a zero pair for `DifferentialPair<T>`.

struct Slot
{
    Optional<int> value;
    int weight;
}

int show(Optional<int> value)
{
    return value.hasValue ? value.value : -1;
}

void main()
{
    // CHECK: partial: 1 -1 -1
    Optional<int> partial[3] = { Optional<int>(1) };
    printf("partial: %d %d %d\n", show(partial[0]), show(partial[1]), show(partial[2]));

    // CHECK: leading none: -1 -1 -1
    Optional<int> leadingNone[3] = { none };
    printf(
        "leading none: %d %d %d\n",
        show(leadingNone[0]),
        show(leadingNone[1]),
        show(leadingNone[2]));

    // CHECK: empty: -1 -1
    Optional<int> empty[2] = {};
    printf("empty: %d %d\n", show(empty[0]), show(empty[1]));

    // CHECK: nested: 1 -1 -1 -1
    Optional<int> nested[2][2] = { { Optional<int>(1), none } };
    printf(
        "nested: %d %d %d %d\n",
        show(nested[0][0]),
        show(nested[0][1]),
        show(nested[1][0]),
        show(nested[1][1]));

    // CHECK: fields: 3 4 -1 0
    Slot slots[2] = { Slot(Optional<int>(3), 4) };
    printf(
        "fields: %d %d %d %d\n",
        show(slots[0].value),
        slots[0].weight,
        show(slots[1].value),
        slots[1].weight);

    // CHECK: pairs: 1 2 0 0
    DifferentialPair<float> pairs[2] = { diffPair(1.0, 2.0) };
    printf(
        "pairs: %d %d %d %d\n",
        int(pairs[0].p),
        int(pairs[0].d),
        int(pairs[1].p),
        int(pairs[1].d));
}
