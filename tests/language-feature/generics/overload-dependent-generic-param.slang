//TEST:INTERPRET(filecheck=CHECK):

// Overload resolution prefers the candidate that restricts its generic type parameters more.
// A type parameter is unconstrained when no constraint mentions it, and constrained when it is the
// subject of a constraint (`U` in `U : IDifferentiable`). A parameter that only appears in the
// target of a constraint on another parameter (`U` in `F : IFunc<U, float>`) is dependent: that
// constraint determines it, and constrains its subject less than a constraint whose target only
// mentions constrained parameters.

interface IBox<U>
{
    U get();
}

interface IPair<A, B>
{
}

interface ITriple<A, B, C>
{
}

interface INamedTriple : ITriple<int, float, bool>
{
}

struct IntBox : IBox<int>
{
    int get() { return 1; }
}

struct Pair : IPair<int, float>
{
}

struct Triple : ITriple<int, float, bool>
{
}

struct NamedTriple : INamedTriple
{
}

struct Plain
{
}

struct Twice : IFunc<float, float>
{
    float operator()(float x) { return 2.0 * x; }
}

struct Square : IDifferentiableFunc<float, float>
{
    [Differentiable]
    float operator()(float x) { return x * x; }
}

// The second candidate constrains `T`. Its constraint leaves `U` dependent, and still costs less
// than the unconstrained `T` of the first.
int unconstrainedOrDependent<T>(T x)
{
    return 1;
}
int unconstrainedOrDependent<T, U>(T x)
    where T : IBox<U>
{
    return 2;
}

// A constraint costs the same however many dependent parameters its target mentions, so the
// second candidate of each pair is still the more specific one.
int unconstrainedOrTwoDependent<T>(T x)
{
    return 1;
}
int unconstrainedOrTwoDependent<T, A, B>(T x)
    where T : IPair<A, B>
{
    return 2;
}

int unconstrainedOrThreeDependent<T>(T x)
{
    return 1;
}
int unconstrainedOrThreeDependent<T, A, B, C>(T x)
    where T : ITriple<A, B, C>
{
    return 2;
}

// The candidates only differ in `U`, which is dependent in the first and constrained in the
// second.
int dependentOrConstrained<T, U>(T x)
    where T : IBox<U>
{
    return 1;
}
int dependentOrConstrained<T, U : IArithmetic>(T x)
    where T : IBox<U>
{
    return 2;
}

// Each candidate accepts every call that the next one accepts.
int mostSpecific<F>(F f)
{
    return 1;
}
int mostSpecific<U, F : IFunc<U, float>>(F f)
{
    return 2;
}
int mostSpecific<U : IDifferentiable, F : IDifferentiableFunc<U, float>>(F f)
{
    return 3;
}

// The last two candidates as methods of two extensions. The target of each constraint also
// mentions the parameter `T` of the extension, which the type of the object fixes, so `T` does not
// make either constraint weaker.
struct Holder<T>
{
    T value;
}

extension<T> Holder<T>
{
    int method<U, F : IFunc<U, T>>(F f) { return 2; }
}

extension<T : IDifferentiable> Holder<T>
{
    int method<U : IDifferentiable, F : IDifferentiableFunc<U, T>>(F f) { return 3; }
}

void main()
{
    // CHECK: 2 2
    printf("%d %d\n", unconstrainedOrDependent(IntBox()), dependentOrConstrained(IntBox()));

    // `NamedTriple` conforms to `ITriple` through `INamedTriple`, which adds the cost of one
    // upcast to the constrained candidate.
    // CHECK-NEXT: 2 2 2
    printf(
        "%d %d %d\n",
        unconstrainedOrTwoDependent(Pair()),
        unconstrainedOrThreeDependent(Triple()),
        unconstrainedOrThreeDependent(NamedTriple()));

    // CHECK-NEXT: 1 2 3
    printf("%d %d %d\n", mostSpecific(Plain()), mostSpecific(Twice()), mostSpecific(Square()));

    Holder<float> holder;
    // CHECK-NEXT: 2 3
    printf("%d %d\n", holder.method(Twice()), holder.method(Square()));
}
