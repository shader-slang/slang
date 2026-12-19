//TEST:SIMPLE(diag=CHECK): -experimental-feature

// Checks that a `ref` accessor cannot return an l-value that has no single address. The
// program can assign to such an l-value, so semantic checking accepts it, and the error comes
// from the step that needs the address.

struct Holder
{
    float4 vector;
    int stored;

    property int viaSetter
    {
        get { return stored; }
        set { stored = newValue; }
    }

    // Two components of a vector are two locations.
    property float2 components
    {
        get { return vector.xz; }

        [mutating]
        ref { return vector.xz; }
//CHECK:                    ^^ the form of this l-value is not valid as the result of a `ref` accessor
//CHECK:                    ^^ this l-value has no single address that a `ref` accessor can return
    }

    // A property that has only `get` and `set` has no location to hand out.
    property int forwarded
    {
        get { return stored; }

        [mutating]
        ref { return viaSetter; }
//CHECK:             ^^^^^^^^^ the form of this l-value is not valid as the result of a `ref` accessor
//CHECK:             ^^^^^^^^^ this l-value has no single address that a `ref` accessor can return
    }
}
