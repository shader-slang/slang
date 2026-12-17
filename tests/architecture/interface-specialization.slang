//TEST:EXECUTABLE:
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=direct -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=optional -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=field -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=nested -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=success -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=failure -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DGLOBAL_INIT -dump-ir-after specializeModule

// Both implementations are known to the compiler. Passing one through a wrapper must
// preserve its data and the choice of method, even when the caller only sees the interface.
interface ITransform
{
    int apply(int x);
}

struct Shift : ITransform
{
    int offset;
    int apply(int x) { return x + offset; }
}

struct Affine : ITransform
{
    int scale;
    int bias;
    int apply(int x) { return scale * x + bias; }
}

[noinline]
ITransform choose(int kind)
{
    if (kind == 0)
        return Shift(3);
    return Affine(2, 1);
}

int direct(int kind)
{
    return choose(kind).apply(5);
}

Optional<ITransform> findTransform(int kind)
{
    if (kind < 0)
        return none;
    return choose(kind);
}

int optional(int kind)
{
    if (let transform = findTransform(kind))
        return transform.apply(5);
    return 13;
}

struct Box
{
    ITransform transform;
}

int field(int kind)
{
    Box box;
    box.transform = choose(kind);
    return box.transform.apply(5);
}

// Keep the return across a call boundary. Specialization must account for the
// populated box as well as none, even though its field has an interface type.
[noinline]
Optional<Box> findBox(int kind)
{
    if (kind < 0)
        return none;

    Box box;
    box.transform = choose(kind);
    return box;
}

int nested(int kind)
{
    if (let box = findBox(kind))
        return box.transform.apply(5);
    return 13;
}

// Exercise each half of the lowered Result independently. The other half has a
// concrete type and a distinct sentinel so a default value cannot pass the test.
ITransform tryChoose(int kind) throws int
{
    if (kind < 0)
        throw 17;
    return choose(kind);
}

int success(int kind)
{
    do
    {
        let transform = try tryChoose(kind);
        return transform.apply(5);
    }
    catch (code : int)
    {
        return code;
    }
}

int throwTransform(int kind) throws ITransform
{
    if (kind < 0)
        return 19;
    throw choose(kind);
}

int failure(int kind)
{
    do
    {
        return try throwTransform(kind);
    }
    catch (transform : ITransform)
    {
        return -transform.apply(5);
    }
}

// Keep the global initializer out of the function-only shader builds.
#ifndef FN
static int initial = choose(1).apply(5);
#endif

#if defined(FN) || defined(GLOBAL_INIT)
RWStructuredBuffer<int> results;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
#ifdef GLOBAL_INIT
    results[tid.x] = initial;
#else
    // Threads 0, 1 and 2 exercise the fallback and both implementations.
    results[tid.x] = FN(int(tid.x) - 1);
#endif
}

// Both implementations are known here. Check only ITransform, since the IR dump can
// also contain unrelated generic library code. Direct calls and tag dispatch are valid.
// IR: ### AFTER specializeModule:
// IR-NOT: = lookupWitness({{[^,]+}}, %ITransform
// IR-NOT: witness_table_t(%ITransform) = extractExistentialWitnessTable(
// IR: ###
// IR: void computeMain
#else
export __extern_cpp int main()
{
    for (int kind = 0; kind < 2; ++kind)
    {
        printf("direct %d optional %d field %d nested %d value %d error %d\n",
            direct(kind), optional(kind), field(kind), nested(kind), success(kind), failure(kind));
    }
    printf("fallbacks %d %d %d %d global %d\n",
        optional(-1), nested(-1), success(-1), failure(-1), initial);
    return 0;
}
#endif
