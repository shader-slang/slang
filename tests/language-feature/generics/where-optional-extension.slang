//TEST:INTERPRET(filecheck=CHECK):

// An optional constraint on a generic extension does not restrict the types
// that the extension applies to. The members are available for every target
// type, and each of them sees whether the constraint is satisfied.

interface IThing
{
    int thing();
}

extension float : IThing
{
    int thing() { return 7; }
}

struct Box<T>
{
    T value;
}

extension<T> Box<T>
    where optional T : IThing
{
    int thingOrZero()
    {
        if (T is IThing)
            return value.thing();
        return 0;
    }

    // The optional constraint of a generic method is decided separately from
    // the one of the extension.
    int countThings<U>(U other)
        where optional U : IThing
    {
        int count = 0;
        if (T is IThing)
            count += 1;
        if (U is IThing)
            count += 10;
        return count;
    }
}

extension<T, let N : int> Array<T, N>
    where optional T : IDifferentiable
{
    int differentiableElementCount()
    {
        if (T is IDifferentiable)
            return N;
        return 0;
    }
}

void main()
{
    Box<float> floatBox = { 1.0f };
    Box<int> intBox = { 1 };

    // CHECK: 7 0
    printf("%d %d\n", floatBox.thingOrZero(), intBox.thingOrZero());

    // CHECK: 11 1 10 0
    printf(
        "%d %d %d %d\n",
        floatBox.countThings(1.0f),
        floatBox.countThings(1),
        intBox.countThings(1.0f),
        intBox.countThings(1));

    float[3] floats = { 1.0f, 2.0f, 3.0f };
    int[4] ints = { 1, 2, 3, 4 };

    // CHECK: 3 0
    printf("%d %d\n", floats.differentiableElementCount(), ints.differentiableElementCount());
}
