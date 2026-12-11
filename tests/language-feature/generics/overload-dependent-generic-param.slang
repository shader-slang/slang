//TEST:INTERPRET(filecheck=CHECK):

// Overload resolution prefers the candidate that restricts its generic type parameters more.
// A type parameter is unconstrained when no constraint mentions it, dependent when it only
// appears in the target of a constraint on another parameter (`U` in `F : IFunc<U, float>`), and
// constrained when it is the subject of a constraint (`U` in `U : IDifferentiable`).

interface IBox<U>
{
    U get();
}

struct IntBox : IBox<int>
{
    int get() { return 1; }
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

// The second candidate constrains `T`, and its dependent parameter `U` costs less than the
// unconstrained `T` of the first.
int unconstrainedOrDependent<T>(T x)
{
    return 1;
}
int unconstrainedOrDependent<T, U>(T x)
    where T : IBox<U>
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

void main()
{
    // CHECK: 2 2
    printf("%d %d\n", unconstrainedOrDependent(IntBox()), dependentOrConstrained(IntBox()));

    // CHECK-NEXT: 1 2 3
    printf("%d %d %d\n", mostSpecific(Plain()), mostSpecific(Twice()), mostSpecific(Square()));
}
