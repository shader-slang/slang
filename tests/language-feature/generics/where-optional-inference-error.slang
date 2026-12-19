//TEST:SIMPLE(diag=CHECK):

// A generic parameter that appears only in an optional constraint is not
// inferred from that constraint. Without a default for the parameter, the
// reference has to give it explicitly.

// A box whose content type is the interface argument `U`.
interface IBox<U>
{
    U get();
}

// A box that fixes the content type to `int`.
struct IntBox : IBox<int>
{
    int get() { return 3; }
}

int sizeOfContent<T, U>(T box)
/*CHECK:
    ^^^^^^^^^^^^^ see declaration of func sizeOfContent<T, U> -> int
*/
    where optional T : IBox<U>
{
    if (T is IBox<U>)
        return sizeof(U);
    return 0;
}

int test()
{
    IntBox box;
    int explicitArguments = sizeOfContent<IntBox, int>(box);
    int inferredArguments = sizeOfContent(box);
//CHECK:                                 ^ could not specialize generic for arguments of type (IntBox)
    return explicitArguments + inferredArguments;
}
