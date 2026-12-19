// A type can declare an initializer that converts a `String` to it implicitly, as a wrapper of
// the hash code of a string does. A string literal is a `StaticString`, and a `StaticString`
// converts to such a type as well: the conversion passes it to the initializer as a `String`.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute

struct HashedString
{
    int hash;

    __implicit_conversion(1)
    __init(String text) { hash = getStringHash(text); }
}

// A type that also converts from `StaticString` uses that initializer for a `StaticString`,
// because it takes the value as it is.
struct TaggedString
{
    int tag;

    __implicit_conversion(1)
    __init(String text) { tag = 1; }

    __implicit_conversion(1)
    __init(StaticString text) { tag = 2; }
}

HashedString makeNorth()
{
    return "north";
}

int hashOf(HashedString value)
{
    return value.hash;
}

// A `String` parameter takes a literal before a parameter of a type that converts from `String`
// does, because the second conversion goes through `String`.
int pick(String text)
{
    return 10;
}
int pick(HashedString value)
{
    return 20;
}

//TEST_INPUT:ubuffer(data=[9 9 9 9 9 9 9 9], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

// HLSL: void computeMain(

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int north = getStringHash("north");
    int south = getStringHash("south");

    // The result of a function.
    // CHECK: 0
    outputBuffer[0] = makeNorth().hash - north;

    // The initial value of a variable.
    HashedString local = "north";
    // CHECK-NEXT: 0
    outputBuffer[1] = local.hash - north;

    // The right-hand side of an assignment.
    local = "south";
    // CHECK-NEXT: 0
    outputBuffer[2] = local.hash - south;

    // An argument.
    // CHECK-NEXT: 0
    outputBuffer[3] = hashOf("south") - south;

    // A `StaticString` that is no literal expression.
    StaticString text = "north";
    HashedString fromVariable = text;
    // CHECK-NEXT: 0
    outputBuffer[4] = fromVariable.hash - north;

    // A `String` converts as it is.
    String name = "south";
    // CHECK-NEXT: 0
    outputBuffer[5] = hashOf(name) - south;

    // CHECK-NEXT: 2
    TaggedString tagged = "north";
    outputBuffer[6] = tagged.tag;

    // CHECK-NEXT: 10
    outputBuffer[7] = pick("north");
}
