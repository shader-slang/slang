//TEST:INTERPRET(filecheck=CHECK):

// An initializer that converts implicitly to an aggregate element initializes that element as a
// whole, so a value of type `T` initializes an `Optional<T>` element of an initializer list.

enum Color
{
    Red,
    Green,
}

struct Pair
{
    int first;
    int second;
}

struct Slot
{
    Optional<int> value;
    int weight;
}

int show(Optional<int> value)
{
    return value.hasValue ? value.value : -1;
}

int showFloat(Optional<float> value)
{
    return value.hasValue ? int(value.value) : -1;
}

void main()
{
    // CHECK: mixed: -1 1
    Optional<int> mixed[2] = { none, 1 };
    printf("mixed: %d %d\n", show(mixed[0]), show(mixed[1]));

    // CHECK: values: 1 2
    Optional<int> values[2] = { 1, 2 };
    printf("values: %d %d\n", show(values[0]), show(values[1]));

    // CHECK: floats: 1 -1 2
    Optional<float> floats[3] = { 1.0, none, 2.0 };
    printf("floats: %d %d %d\n", showFloat(floats[0]), showFloat(floats[1]), showFloat(floats[2]));

    // CHECK: enums: 1 0
    Optional<Color> colors[2] = { Color.Green, none };
    printf("enums: %d %d\n", colors[0].hasValue ? int(colors[0].value) : -1, colors[1].hasValue ? 1 : 0);

    // CHECK: nested: 1 -1 -1 4
    Optional<int> nested[2][2] = { 1, none, none, 4 };
    printf(
        "nested: %d %d %d %d\n",
        show(nested[0][0]),
        show(nested[0][1]),
        show(nested[1][0]),
        show(nested[1][1]));

    // CHECK: fields: 1 2 -1 4
    Slot slots[2] = { 1, 2, none, 4 };
    printf(
        "fields: %d %d %d %d\n",
        show(slots[0].value),
        slots[0].weight,
        show(slots[1].value),
        slots[1].weight);

    // CHECK: conditional: 1 2
    Conditional<float, true> conditionals[2] = { 1.0, 2.0 };
    printf(
        "conditional: %d %d\n",
        showFloat(conditionals[0].get()),
        showFloat(conditionals[1].get()));

    // A scalar that does not convert to the element still initializes its first member, and a
    // scalar is always one component of a vector, with or without a modifier on the vector type.

    // CHECK: struct: 0 1 2 3
    Pair pairs[2] = { 0, 1, 2, 3 };
    printf("struct: %d %d %d %d\n", pairs[0].first, pairs[0].second, pairs[1].first, pairs[1].second);

    // CHECK: vector: 1 2 3 4
    float2 vectors[2] = { 1, 2, 3, 4 };
    printf(
        "vector: %d %d %d %d\n",
        int(vectors[0].x),
        int(vectors[0].y),
        int(vectors[1].x),
        int(vectors[1].y));

    // CHECK: modified vector: 1 2 3 4
    snorm float2 modified[2] = { 1, 2, 3, 4 };
    printf(
        "modified vector: %d %d %d %d\n",
        int(modified[0].x),
        int(modified[0].y),
        int(modified[1].x),
        int(modified[1].y));
}
