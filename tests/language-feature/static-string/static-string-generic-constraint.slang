// A string literal is a `StaticString`. When it is passed for a generic type parameter whose
// constraint `StaticString` does not satisfy and `String` does, the parameter is inferred as
// `String`, the type that the literal converts to, in the way `sqrt(2)` infers `float`. Code
// that was written when a literal was a `String` relies on it:
//
//     extension String : IPrintable { ... }
//     void println<T : IPrintable>(T value);
//     println("text");

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute

// Only `String` and `int` conform to `INamed`.
interface INamed
{
    int id();
}
extension String : INamed
{
    int id() { return getStringHash(this); }
}
extension int : INamed
{
    int id() { return this; }
}

// `String` and `StaticString` both conform to `ITagged`.
interface ITagged
{
    int tag();
}
extension String : ITagged
{
    int tag() { return 1; }
}
extension StaticString : ITagged
{
    int tag() { return 2; }
}

int idOf<T : INamed>(T value)
{
    return value.id();
}

int idOfBoth<T : INamed>(T a, T b)
{
    return a.id() + b.id();
}

int idOfTwo<A : INamed, B : INamed>(A a, B b)
{
    return a.id() + b.id();
}

int tagOf<T : ITagged>(T value)
{
    return value.tag();
}

// A parameter of the type `StaticString` takes a literal as it is, so this overload is the
// better one for a literal.
int pick<T : INamed>(T value)
{
    return 10;
}
int pick(StaticString value)
{
    return 20;
}

// The `String` overload takes a literal before the generic one does, as it did when a literal
// was a `String`.
int choose<T : INamed>(T value)
{
    return 10;
}
int choose(String value)
{
    return 20;
}

//TEST_INPUT:ubuffer(data=[9 9 9 9 9 9 9 9 9 9], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

// HLSL: void computeMain(

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int north = getStringHash("north");
    int south = getStringHash("south");

    // One literal.
    // CHECK: 0
    outputBuffer[0] = idOf("north") - north;

    // Two literals for one type parameter.
    // CHECK-NEXT: 0
    outputBuffer[1] = idOfBoth("north", "south") - north - south;

    // A literal for one of two type parameters.
    // CHECK-NEXT: 3
    outputBuffer[2] = idOfTwo("north", 3) - north;

    // A `StaticString` that is no literal expression.
    StaticString text = "south";
    // CHECK-NEXT: 0
    outputBuffer[3] = idOf(text) - south;

    // A `String` and a literal for one type parameter.
    String name = "north";
    // CHECK-NEXT: 0
    outputBuffer[4] = idOfBoth(name, "south") - north - south;
    // CHECK-NEXT: 0
    outputBuffer[5] = idOfBoth("south", name) - north - south;

    // `StaticString` satisfies the constraint, so the type parameter is `StaticString`.
    // CHECK-NEXT: 2
    outputBuffer[6] = tagOf("north");
    // CHECK-NEXT: 1
    outputBuffer[7] = tagOf(name);

    // CHECK-NEXT: 20
    outputBuffer[8] = pick("north");
    // CHECK-NEXT: 20
    outputBuffer[9] = choose("north");
}
