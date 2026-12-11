//TEST:EXECUTABLE:

// Checks that a differentiable generic function with a local variable of the generic type
// compiles for the host and computes the right derivatives. Lowering marks the end of the
// scope of such a variable with `keepAliveUntilHere`, because the variable can hold a class
// reference once the function is specialized, and the marker is still in the function when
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

[Differentiable]
float scaleAndSquare<T : IScale>(T scaler, float x)
{
    T copy = scaler;
    let scaled = copy.scale(x);
    return scaled * x;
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
    return 0;
}
