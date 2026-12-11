//TEST:INTERPRET(filecheck=CHECK):

// An optional constraint on a generic extension does not restrict the types
// that the extension applies to. The members are available for every target
// type, and each of them sees whether the constraint is satisfied.

// The interface that the optional constraints below ask about. `float` is the
// only type in this test that conforms to it.
interface IThing
{
    int thing();
}

extension float : IThing
{
    int thing() { return 7; }
}

// The target type of the generic extension below.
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

    // Returns 1 if `T : IThing` is satisfied, plus 10 if `U : IThing` is. The
    // optional constraint of the method is decided separately from the one of
    // the extension, so all four results occur.
    int conformanceCode<U>(U other)
        where optional U : IThing
    {
        int code = 0;
        if (T is IThing)
            code += 1;
        if (U is IThing)
            code += 10;
        return code;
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
        floatBox.conformanceCode(1.0f),
        floatBox.conformanceCode(1),
        intBox.conformanceCode(1.0f),
        intBox.conformanceCode(1));

    float[3] floats = { 1.0f, 2.0f, 3.0f };
    int[4] ints = { 1, 2, 3, 4 };

    // CHECK: 3 0
    printf("%d %d\n", floats.differentiableElementCount(), ints.differentiableElementCount());
}
