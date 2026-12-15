// An interface implementation with a `NativeString` field. A `NativeString` is a `const char*`,
// so dynamic dispatch packs the field into the AnyValue as the address that it holds, in the
// same way as a pointer field. The string must still be readable after unpacking.

//TEST:COMPARE_COMPUTE(targets=cpu+llvm, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

interface INamed
{
    NativeString getName();
}

struct Named : INamed
{
    NativeString name;
    NativeString getName() { return name; }
}

struct Numbered : INamed
{
    int id;
    NativeString getName() { return "numbered"; }
}

INamed makeNamed(int id, NativeString name)
{
    if (id == 0)
    {
        Named named;
        named.name = name;
        return named;
    }
    else
    {
        Numbered numbered;
        numbered.id = id;
        return numbered;
    }
}

struct NameHolder
{
    int id;
    NativeString name;
}

struct AddressHolder
{
    int id;
    uint64_t address;
}

// Returns the number of characters of `name`, which reads the characters that `name` points to.
int lengthOf(NativeString name)
{
    let characters = Ptr<int8_t>(name.getBuffer());
    int length = 0;
    while (characters[length] != 0)
        length++;
    return length;
}

//TEST_INPUT:ubuffer(data=[0 1], stride=4):name=typeSelector
RWStructuredBuffer<uint> typeSelector;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    // The `Named` path returns the string that the packed field points to.
    var named = makeNamed(typeSelector[0], "hello");
    // CHECK: 5
    outputBuffer[0] = lengthOf(named.getName());

    var numbered = makeNamed(typeSelector[1], "hello");
    // CHECK: 8
    outputBuffer[1] = lengthOf(numbered.getName());

    // `reinterpret` packs its operand into an AnyValue and unpacks the result from it, so the
    // address goes through the same packing on the way to `AddressHolder` and back.
    NameHolder holder;
    holder.id = 3;
    holder.name = "reinterpret";
    let address = reinterpret<AddressHolder>(holder);
    let restored = reinterpret<NameHolder>(address);
    // CHECK: 11
    outputBuffer[2] = lengthOf(restored.name);
    // CHECK: 3
    outputBuffer[3] = restored.id;
}
