//TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry computeMain

// On a host target a `String` is an object that is created when the program runs. A constant is
// no storage, so the code that uses a constant makes the strings that its value holds: a
// literal, a table of literals and a struct of literals are accepted. A call in the initial
// value of a `static const` variable runs once, so it cannot be repeated at each use, and a
// constant that a call computes from a string, or as a string, is an error. So is a string that
// is made from the pointer that a call returns, because each use would read the bytes behind
// the pointer anew. A variable that is `static` without `const` is storage, and accepted.

RWStructuredBuffer<int> outputBuffer;

// A struct that holds a `String`, for a constant aggregate of literals.
struct Label
{
    String text;
    int id;
}

int measure(String text)
{
    return text.length;
}

String makeText()
{
    return "made";
}

static const String kName = "name";
static const String kNames[2] = { "first", "second" };
static const Label kLabel = { "constant", 7 };
static String gNames[2] = { "first", "second" };

int readLength()
{
    static const int kLength = measure("name");
//CHECK:                              ^ unsupported use of a String in a static const variable
//CHECK:                              ^ the value of a static const variable is computed here with a String, by a call or a read of a variable; on this target a String is an object that is made at each use of the constant, which would repeat the computation. Declare the variable 'static' without 'const'
    return kLength;
}

int readTextLength()
{
    static const String kText = makeText();
//CHECK:                                ^ unsupported use of a String in a static const variable
//CHECK:                                ^ the value of a static const variable is computed here with a String, by a call or a read of a variable; on this target a String is an object that is made at each use of the constant, which would repeat the computation. Declare the variable 'static' without 'const'
    return kText.length;
}

NativeString nativeText()
{
    return "native";
}

int readNativeTextLength()
{
    static const String kNative = nativeText();
//CHECK:                                    ^ unsupported use of a String in a static const variable
//CHECK:                                    ^ the value of a static const variable is computed here with a String, by a call or a read of a variable; on this target a String is an object that is made at each use of the constant, which would repeat the computation. Declare the variable 'static' without 'const'
    return kNative.length;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int index = outputBuffer[2];
    outputBuffer[0] = kName.length + gNames[index].length;
    outputBuffer[1] = kNames[index].length + kLabel.id + readLength() + readTextLength();
    outputBuffer[3] = readNativeTextLength();
}
