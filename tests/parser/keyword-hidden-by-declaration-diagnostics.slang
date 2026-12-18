//TEST:SIMPLE(diag=CHECK,non-exhaustive):

// A declaration whose name is also a keyword hides the keyword in the scope of the declaration,
// so the syntax that the keyword introduces is not available there. A statement that starts
// with the name is a declaration or an expression statement that uses the declaration.

// Both `return` tokens of the second statement name the local variable, so the statement ends
// where the `+` is.
int localNamedReturn(int x)
{
    int return = x;
    return return + 1;
//CHECK:          ^ E20001
//CHECK:          ^ unexpected '+', expected ';'
}

// The statement that starts with `defer` is an expression statement that reads the local
// variable, so it ends where the `{` is.
int localNamedDefer()
{
    int result = 0;
    int defer = 1;
    defer { result = defer; }
//CHECK:  ^ E20001
//CHECK:  ^ unexpected '{', expected ';'
    return result;
}

// Inside `Factory`, `new` names the method, so `new Factory(f)` is not a `new` expression.
class Factory
{
    int first;
    __init(int f) { first = f; }
    static Factory new(int f) { return new Factory(f); }
//CHECK:                                   ^^^^^^^ E20001
//CHECK:                                   ^^^^^^^ unexpected identifier, expected ';'
}
