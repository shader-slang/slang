//TEST:INTERPRET(filecheck=CHECK):

// An optional constraint does not take part in inferring generic arguments. A
// call infers the arguments that the same declaration without the constraint
// would get, and the constraint is then decided for those arguments.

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

int thingOrZero<T>(T x)
    where optional T : IThing
{
    if (T is IThing)
        return x.thing();
    return 0;
}

int isDifferentiable<T>(T x)
    where optional T : IDifferentiable
{
    if (T is IDifferentiable)
        return 1;
    return 0;
}

int sizeOfArgument<T>(T x)
    where optional T : IDifferentiable
{
    return sizeof(T);
}

// A required constraint on the same parameter still takes part in inference:
// an `int` argument solves `T = float`, and the optional constraint is decided
// for `float`.
int thingOfFloat<T : __BuiltinFloatingPointType>(T x)
    where optional T : IThing
{
    if (T is IThing)
        return x.thing();
    return 0;
}

// `IBox` and `IOther` are two generic interfaces that one type can conform to
// with different arguments.
interface IBox<U>
{
    U get();
}

interface IOther<U>
{
    U other();
}

// `Small` and `Large` differ in size, so `sizeof(U)` shows which of them was
// solved for `U`.
struct Small
{
    int a;
}

struct Large
{
    int a;
    int b;
}

// A type whose two conformances disagree about the interface argument.
struct Both : IBox<Small>, IOther<Large>
{
    Small get() { return Small(1); }
    Large other() { return Large(1, 2); }
}

// The required constraint determines `U = Large`. The optional constraint
// mentions `U` as well, but it neither proposes `U = Small` nor rejects the
// call; it is unsatisfied for `U = Large`.
int sizeOfOther<T, U>(T x)
    where T : IOther<U>
    where optional T : IBox<U>
{
    if (T is IBox<U>)
        return -1;
    return sizeof(U);
}

// `U` appears only in the optional constraint, so it is not inferred from the
// `IBox<Small>` conformance of the argument. It takes its default, and the
// constraint is unsatisfied for `U = int16_t`.
int sizeOfDefault<T, U = int16_t>(T x)
    where optional T : IBox<U>
{
    if (T is IBox<U>)
        return -1;
    return sizeof(U);
}

void main()
{
    // `int` converts to `float`, which conforms to `IThing`, but the argument
    // decides `T = int`.
    // CHECK: 0 7 0
    printf("%d %d %d\n", thingOrZero(4), thingOrZero(4.0f), thingOrZero<int>(4));

    // CHECK: 0 1 0
    printf(
        "%d %d %d\n",
        isDifferentiable(4),
        isDifferentiable(4.0f),
        isDifferentiable<int>(4));

    // CHECK: 1 2 8
    printf(
        "%d %d %d\n",
        sizeOfArgument(int8_t(4)),
        sizeOfArgument(int16_t(4)),
        sizeOfArgument(4.0lf));

    // CHECK: 7
    printf("%d\n", thingOfFloat(4));

    // CHECK: 8
    Both both;
    printf("%d\n", sizeOfOther(both));

    // CHECK: 2
    printf("%d\n", sizeOfDefault(both));
}
