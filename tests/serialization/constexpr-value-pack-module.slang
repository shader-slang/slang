//TEST_IGNORE_FILE:

module "constexpr-value-pack-module";

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `D`.
public struct Dims<let each D : int>
{
    public int data[countof(D)];

    // Returns the sum of the dimensions plus the last element of `data`, so `D` must not be
    // empty.
    public int weightedSum()
    {
        int s = 0;
        expand (s += each D);
        return s + data[countof(D) - 1];
    }
}

// Returns the weighted sum of `d`. The parameter type has a compile-time value pack as its
// generic argument, so the IR of this module holds a `constexprMakeValuePack`.
public int total(Dims<4, 8> d)
{
    return d.weightedSum();
}
