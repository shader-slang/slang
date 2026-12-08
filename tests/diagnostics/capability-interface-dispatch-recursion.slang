// The specialized-interface-dispatch capability scan must terminate on recursive generic
// call chains: mutually recursive callees (f <-> g) revisit the same specialization, and
// a self-recursive callee whose type argument grows each hop (f<Wrap<L>> inside f<L>)
// never revisits one — the scan's depth budget bounds it. Both shapes compile clean.
//TEST:SIMPLE: -entry main -stage compute -target hlsl -no-codegen -DMUTUAL
//TEST:SIMPLE: -entry main -stage compute -target hlsl -no-codegen -DGROWING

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

int g<T : IThing>(T t);

int f<L : IThing>(L x)
{
    int r = 0;
#if defined(MUTUAL)
    r = g<Wrap<L>>(Wrap<L>());
#elif defined(GROWING)
    r = f<Wrap<L>>(Wrap<L>());
#endif
    return r + x.get();
}

int g<T : IThing>(T t)
{
#if defined(MUTUAL)
    return f<Wrap<T>>(Wrap<T>());
#else
    return 0;
#endif
}

RWStructuredBuffer<int> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    f<Concrete>(Concrete());
    output[0] = 0;
}
