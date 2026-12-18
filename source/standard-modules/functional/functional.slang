/**
Experimental higher-order operations for finite builtin aggregate types.

@remarks Importers must enable experimental features. The API is intentionally outside `core` so
its names and signatures can evolve while practical experience is gathered.
*/
[ExperimentalModule]
module functional;

/// Calls `function` with `argument`.
///
/// The array operations below hand this function to the instructions that build their result.
/// An instruction therefore always calls a function of the plain signature
/// `(TFunc, TArgument) -> TResult`, whether `TFunc` is a lambda, a user-defined function object,
/// or a type whose `IFunc` implementation is chosen at run time.
[ForceInline]
internal TResult __invoke<TResult, TArgument, TFunc : IFunc<TResult, TArgument>>(
    TFunc function,
    TArgument argument)
{
    return function(argument);
}

/// Adds higher-order element operations to fixed-size arrays.
public extension<T, let N : int> Array<T, N>
{
    /// Applies `function` to every element and returns the results in an array of the same length.
    [ForceInline]
    public Array<U, N> map<U, F : IFunc<U, T>>(F function)
    {
        static_assert(N != int.maxValue, "map requires an array with a statically known length");
        return __mapWithFunctor(this, __invoke<U, T, F>, function);
    }

    /// Applies `function` to every element and returns the results in an array of the same length.
    [ForceInline]
    public Array<U, N> map<U>(functype(T) -> U function)
    {
        static_assert(N != int.maxValue, "map requires an array with a statically known length");
        return __mapWithFunction(this, function);
    }

    /// Generates an array by evaluating `elementAt` once for every element index.
    [ForceInline]
    public static This generate<F : IFunc<T, int>>(F elementAt)
    {
        static_assert(
            N != int.maxValue,
            "generate requires an array with a statically known length");
        return __generate(__invoke<T, int, F>, elementAt);
    }

    /// Initializes an array by evaluating `elementAt` once for every element index.
    [ForceInline]
    public __init<F : IFunc<T, int>>(F elementAt)
    {
        this = This.generate(elementAt);
    }

    // The operations above produce their result with a single instruction instead of a loop
    // that assigns the elements of a variable one at a time. An array whose elements hold class
    // references has no default value to start such a variable with, and an instruction that
    // yields the whole array never exposes an array that is only partly initialized.
    //
    // Each instruction calls `call` once per element, in index order. `call` takes `function`
    // as its first argument when there is one.

    __intrinsic_op(mapComposite)
    internal static Array<U, N> __mapWithFunctor<U, TFunc>(
        This source,
        functype(TFunc, T) -> U call,
        TFunc function);

    __intrinsic_op(mapComposite)
    internal static Array<U, N> __mapWithFunction<U>(This source, functype(T) -> U call);

    __intrinsic_op(generateComposite)
    internal static This __generate<TFunc>(functype(TFunc, int) -> T call, TFunc function);
}

/// Adds higher-order element operations to builtin vectors.
public extension<T, let N : int> vector<T, N>
{
    /// Applies `function` to every element and returns the results in a vector of the same length.
    [ForceInline]
    public vector<U, N> map<U, F : IFunc<U, T>>(F function)
    {
        vector<U, N> result;
        [ForceUnroll]
        for (int index = 0; index < N; ++index)
            result[index] = function(this[index]);
        return result;
    }

    /// Applies `function` to every element and returns the results in a vector of the same length.
    [ForceInline]
    public vector<U, N> map<U>(functype(T) -> U function)
    {
        vector<U, N> result;
        [ForceUnroll]
        for (int index = 0; index < N; ++index)
            result[index] = function(this[index]);
        return result;
    }

    /// Generates a vector by evaluating `elementAt` once for every element index.
    [ForceInline]
    public static This generate<F : IFunc<T, int>>(F elementAt)
    {
        This result;
        [ForceUnroll]
        for (int index = 0; index < N; ++index)
            result[index] = elementAt(index);
        return result;
    }

    /// Initializes a vector by evaluating `elementAt` once for every element index.
    [ForceInline]
    public __init<F : IFunc<T, int>>(F elementAt)
    {
        this = This.generate(elementAt);
    }
}

/// Adds higher-order element operations to builtin matrices.
public extension<T, let R : int, let C : int, let L : MatrixLayoutMode> matrix<T, R, C, L>
{
    /// Applies `function` to every element and preserves the matrix dimensions and layout.
    [ForceInline]
    public matrix<U, R, C, L> map<U, F : IFunc<U, T>>(F function)
    {
        matrix<U, R, C, L> result;
        [ForceUnroll]
        for (int row = 0; row < R; ++row)
        {
            [ForceUnroll]
            for (int column = 0; column < C; ++column)
                result[row][column] = function(this[row][column]);
        }
        return result;
    }

    /// Applies `function` to every element and preserves the matrix dimensions and layout.
    [ForceInline]
    public matrix<U, R, C, L> map<U>(functype(T) -> U function)
    {
        matrix<U, R, C, L> result;
        [ForceUnroll]
        for (int row = 0; row < R; ++row)
        {
            [ForceUnroll]
            for (int column = 0; column < C; ++column)
                result[row][column] = function(this[row][column]);
        }
        return result;
    }

    /// Generates a matrix by evaluating `elementAt` once for every row and column index pair.
    [ForceInline]
    public static This generate<F : IFunc<T, int, int>>(F elementAt)
    {
        This result;
        [ForceUnroll]
        for (int row = 0; row < R; ++row)
        {
            [ForceUnroll]
            for (int column = 0; column < C; ++column)
                result[row][column] = elementAt(row, column);
        }
        return result;
    }

    /// Initializes a matrix by evaluating `elementAt` once for every row and column index pair.
    [ForceInline]
    public __init<F : IFunc<T, int, int>>(F elementAt)
    {
        this = This.generate(elementAt);
    }
}
