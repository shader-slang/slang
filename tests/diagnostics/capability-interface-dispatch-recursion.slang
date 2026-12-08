// The specialized-interface-dispatch capability scan must terminate on recursive generic
// call chains. Each run pins one mechanism:
//   - MUTUAL: f<Concrete> and g<Concrete> call each other at unchanged type arguments, so
//     the scan revisits the identical (hash-consed) specialization and terminates through
//     the per-computation scan guard.
//   - GROWING: f<L> calls f<Wrap<L>>, hash-consing a fresh specialization per hop, so the
//     guard never fires and only the scan's depth budget terminates the chain.
//   - SELF_CYCLE: an implementation whose body dispatches back to itself through a
//     specialized callee (Self::get -> via<Self> -> x.get() resolves to the mid-check
//     Self::get) compiles clean: the scan skips a resolved implementation whose own
//     capability check is on the stack rather than diagnosing a cyclic reference.
//TEST:SIMPLE: -entry main -stage compute -target hlsl -no-codegen -DMUTUAL
//TEST:SIMPLE: -entry main -stage compute -target hlsl -no-codegen -DGROWING
//TEST:SIMPLE: -entry main -stage compute -target hlsl -no-codegen -DSELF_CYCLE

interface IThing
{
    int get();
}

struct Wrap<T> : IThing
{
    int get() { return 0; }
}

struct Concrete : IThing
{
    int get() { return 1; }
}

#if defined(SELF_CYCLE)

int via<L : IThing>(L x)
{
    return x.get();
}

struct Self : IThing
{
    int get() { return via<Self>(Self()); }
}

#else

int f<L : IThing>(L x)
{
#if defined(MUTUAL)
    return g<L>(x);
#elif defined(GROWING)
    return f<Wrap<L>>(Wrap<L>());
#else
    return 0;
#endif
}

int g<T : IThing>(T t)
{
    return f<T>(t);
}

#endif

RWStructuredBuffer<int> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
#if defined(SELF_CYCLE)
    Self s;
    output[0] = s.get();
#else
    output[0] = f<Concrete>(Concrete());
#endif
}
