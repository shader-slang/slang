//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=2):

// Differentiating a method bound to an instance, as `fwd_diff(obj.method)`, produces a
// derivative that takes the receiver as an explicit first argument, as
// `fwd_diff(obj.method)(obj, ...)`. A derivative attribute or a static method needs no receiver.
// An unqualified overloaded method name inside its own type selects no receiver, so its
// derivative is still rejected.

interface ICurve
{
    [Differentiable]
    float eval(float t);
}

struct Foo
{
    float x;

    [Differentiable]
    [NoDiffThis]
    float compute(float t) { return x * t; }
//CHECK:  ^^^^^^^ candidate: func Foo.compute(float) -> float

    [Differentiable]
    [NoDiffThis]
    float compute(float2 t) { return x * t.x; }
//CHECK:  ^^^^^^^ candidate: func Foo.compute(float2) -> float

    [Differentiable]
    static float scale(float t) { return 2.0 * t; }

    // A derivative attribute names a method of the same type.
    [ForwardDerivativeOf(scale)]
    static DifferentialPair<float> scaleFwd(DifferentialPair<float> t)
    {
        return diffPair(2.0 * t.p, 2.0 * t.d);
    }

    [Differentiable]
    [NoDiffThis]
    float useImplicitThis(float t)
    {
        return __fwd_diff(compute)(diffPair(t, 1.0)).d;
//CHECK:                          ^ no overload applicable to arguments of type (DifferentialPair<float>)
    }

    [Differentiable]
    [NoDiffThis]
    float useThis(float t)
    {
        return __fwd_diff(this.compute)(this, diffPair(t, 1.0)).d;
    }
}

// A derivative attribute names a method, so an explicit `this` is accepted.
struct Scaled
{
    float scale;

    [NoDiffThis]
    float eval(float x) { return scale * x * x; }

    [NoDiffThis]
    [ForwardDerivativeOf(this.eval)]
    DifferentialPair<float> evalForward(DifferentialPair<float> x)
    {
        return diffPair(scale * x.p * x.p, scale * 2.0 * x.p * x.d);
    }
}

// Through an instance, the static overload needs no receiver.
struct Mixed
{
    [Differentiable]
    static float compute(float t) { return t * t; }

    [Differentiable]
    [NoDiffThis]
    float compute(float2 t) { return t.x; }
}

float testMixed(Mixed mixed)
{
    return __fwd_diff(mixed.compute)(diffPair(3.0, 1.0)).d;
}

void test()
{
    Foo foo;
    foo.x = 1.0;
    __fwd_diff(foo.compute)(foo, DifferentialPair<float>(1.0, 1.0));

    // A static method may still be referenced through an instance.
    __fwd_diff(foo.scale)(DifferentialPair<float>(1.0, 1.0));
}

float testGeneric<C : ICurve>(C c, float t)
{
    var p = diffPair(t);
    __bwd_diff(c.eval)(c, p, 1.0);
    return __fwd_diff(c.eval)(c, diffPair(t, 1.0)).d;
}

struct GenericOverloads
{
    [Differentiable]
    [NoDiffThis]
    float eval<T>(float x) { return x * x; }

    [Differentiable]
    [NoDiffThis]
    float eval<T>(float2 x) { return x.x * x.y; }
}

// Explicit generic arguments specialize both overloads. Ordinary parameter types
// still need overload resolution, so the operand is an OverloadedExpr2.
float testSpecializedOverloads(GenericOverloads s)
{
    return __fwd_diff(s.eval<float>)(s, diffPair(1.0, 1.0)).d;
}

void testSpecializedBackwardOverloads(GenericOverloads s)
{
    var x = diffPair(1.0);
    __bwd_diff(s.eval<float>)(s, x, 1.0);
}
