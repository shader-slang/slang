//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that a differentiable generic function with a local variable and a temporary of the
// generic type compiles for the host and computes the right derivatives. Lowering marks the
// end of the scope of such a variable with `keepAliveUntilHere`, and holds such a temporary in
// the temp scope of its full expression, because the value can hold a class reference once
// the function is specialized. The marker and the temp scope are still in the function when
// automatic differentiation transforms it.

interface IScale
{
    [Differentiable]
    float scale(float x);
}

struct Twice : IScale
{
    [Differentiable]
    float scale(float x)
    {
        return 2.0 * x;
    }
}

T identity<T>(T value)
{
    return value;
}

[Differentiable]
float scaleAndSquare<T : IScale>(T scaler, float x)
{
    T copy = scaler;
    let scaled = copy.scale(x);
    return scaled * x;
}

// The results of the calls of `identity` are temporaries, one of them of an operand of `?:`.
[Differentiable]
float scaleTemporaries<T : IScale>(T scaler, float x, bool flag)
{
    let scaled = identity(scaler).scale(x);
    return scaled * x + (flag ? identity(scaler).scale(x) : x);
}

export __extern_cpp int main()
{
    Twice twice;

    // 2x^2 at 3, and its derivative 4x.
    let forward = fwd_diff(scaleAndSquare)(twice, diffPair(3.0, 1.0));
    printf("forward: %.1f %.1f\n", forward.p, forward.d);

    var x = diffPair(3.0);
    bwd_diff(scaleAndSquare)(twice, x, 1.0);
    printf("backward: %.1f\n", x.d);

    // 2x^2 + 2x at 3, and its derivative 4x + 2.
    let forwardTemporaries = fwd_diff(scaleTemporaries)(twice, diffPair(3.0, 1.0), true);
    printf("forward: %.1f %.1f\n", forwardTemporaries.p, forwardTemporaries.d);

    // The derivative of 2x^2 + x is 4x + 1.
    var y = diffPair(3.0);
    bwd_diff(scaleTemporaries)(twice, y, false, 1.0);
    printf("backward: %.1f\n", y.d);
    return 0;
}
