//TEST:EXECUTABLE:
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=direct -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=optional -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=field -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=nested -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=success -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DFN=failure -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=IR): -target hlsl -DGLOBAL_INIT -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=FLOW): -target hlsl -DCHECK_FLOW -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=FLOW): -target host-cpp -whole-program -dump-ir-after specializeModule

// Both implementations are known to the compiler. Passing one through a wrapper must
// preserve its data and the choice of method, even when the caller only sees the interface.
interface ITransform
{
    int apply(int x);
}

// Add a fixed offset to the input.
struct Shift : ITransform
{
    int offset;
    int apply(int x) { return x + offset; }
}

// Scale the input before adding the bias.
struct Affine : ITransform
{
    int scale;
    int bias;
    int apply(int x) { return scale * x + bias; }
}

// Choose Shift(3) for zero and Affine(2, 1) for every other kind.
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

// Return none for negative kinds and the selected transform otherwise.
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

// Carry the interface through a struct field before dispatch.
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
// Return none for negative kinds and a box containing the selected transform otherwise.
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

// Check the return operands before a later pass can repair them. Just finding
// makeOptionalValue is insufficient if both branches actually return none.
// FLOW: {{^}}### AFTER specializeModule:
// FLOW-LABEL: {{^}}func %findBox
// FLOW: [[EMPTY:%[^ ]+]] : Optional(%Box) = makeOptionalNone
// FLOW: return_val([[EMPTY]])
// FLOW: [[BOX:%[^ ]+]] : Ptr(%Box) = var
// FLOW: [[FIELD:%[^ ]+]] : {{.*}} = get_field_addr([[BOX]], %transform)
// FLOW: [[CHOSEN:%[^ ]+]] : {{.*}} = call %choose(
// FLOW: store([[FIELD]], [[CHOSEN]])
// FLOW: [[LOADED:%[^ ]+]] : %Box = load([[BOX]])
// FLOW: [[PRESENT:%[^ ]+]] : Optional(%Box) = makeOptionalValue([[LOADED]])
// FLOW: return_val([[PRESENT]])
// FLOW-LABEL: }

// Exercise each half of the lowered Result independently. The other half has a
// concrete type and a distinct sentinel so a default value cannot pass the test.
// Throw 17 for negative kinds and return the selected transform otherwise.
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

// Return 19 for negative kinds and throw the selected transform otherwise.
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

// Each wrapper must return the Result that contains the chosen interface.
// FLOW-LABEL: {{^}}func %tryChoose
// FLOW: [[VALUE:%[^ ]+]] : {{.*}} = call %choose(
// FLOW: [[OK:%[^ ]+]] : {{.*}} = makeResultValue([[VALUE]])
// FLOW: return_val([[OK]])
// FLOW-LABEL: }
// FLOW-LABEL: {{^}}func %throwTransform
// FLOW: [[ERROR:%[^ ]+]] : {{.*}} = call %choose(
// FLOW: [[ERR:%[^ ]+]] : {{.*}} = makeResultError([[ERROR]])
// FLOW: return_val([[ERR]])
// FLOW-LABEL: }

// Keep the global initializer out of the function-only shader builds.
#ifndef FN
static int initial = choose(1).apply(5);
#endif

// The initializer must use the result of dispatch, even if a later pass folds it.
// FLOW-LABEL: {{^}}global_var %initial
// FLOW: [[TRANSFORM:%[^ ]+]] : {{.*}} = call %choose(1 : Int)
// FLOW-DAG: [[TAG:%[^ ]+]] : {{.*}} = GetTagFromTaggedUnion([[TRANSFORM]])
// FLOW-DAG: [[DATA:%[^ ]+]] : {{.*}} = GetValueFromTaggedUnion([[TRANSFORM]])
// FLOW: [[INITIAL:%[^ ]+]] : Int = call {{%[^(]+}}([[TAG]], [[DATA]], 5 : Int)
// FLOW: return_val([[INITIAL]])
// FLOW-LABEL: }
// FLOW: {{^}}###

#if defined(FN) || defined(GLOBAL_INIT) || defined(CHECK_FLOW)
RWStructuredBuffer<int> results;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
#if defined(CHECK_FLOW)
    // Keep the same producers reachable in both the shader and the host program.
    int kind = int(tid.x) - 1;
    results[tid.x] = nested(kind) + success(kind) + failure(kind) + initial;
#elif defined(GLOBAL_INIT)
    results[tid.x] = initial;
#else
    // Threads 0, 1 and 2 exercise the fallback and both implementations.
    results[tid.x] = FN(int(tid.x) - 1);
#endif
}

// The individual shader checks allow either direct calls or tag dispatch. Check
// only ITransform since the dump can contain unrelated generic library code.
// Anchor the dump markers and assignments so debug source text cannot match the rules.
// IR: {{^}}### AFTER specializeModule:
// IR-NOT: {{^[^=]*}}= lookupWitness({{[^,]+}}, %ITransform
// IR-NOT: {{^[^=]*}}witness_table_t(%ITransform) = extractExistentialWitnessTable(
// IR: {{^}}###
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
