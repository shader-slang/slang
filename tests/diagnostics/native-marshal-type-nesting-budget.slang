//TEST:SIMPLE(diag=CHECK): -target host-cpp

// Verify that recording the `__INativeMarshal` conformances of a native signature reports the
// shared nesting diagnostic for a type that holds ever larger instances of itself, instead of
// recursing indefinitely.

struct Chain<T>
{
    int value;
    Ptr<Chain<Chain<T>>> next;
}

[DllImport("native", "importChain")]
void importChain(Ptr<Chain<int>> chain);
/*CHECK:
     ^^^^^^^^^^^ maximum type nesting level exceeded
*/
