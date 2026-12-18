//TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry computeMain

// On a host target a `String` is an object that is created when the program runs. A constant is
// no storage, and its initializer runs once, so the value of a `static const` variable can
// neither hold a string nor be computed from one. A constant whose value is a string literal is
// accepted, because each use of it makes a string of the literal, and so is a variable that is
// `static` without `const`, which is storage.

RWStructuredBuffer<int> outputBuffer;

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
static String gNames[2] = { "first", "second" };

static const String kNames[2] = { "first", "second" };
//CHECK:                        ^ unsupported use of a String in a static const variable
//CHECK:                        ^ the value of a static const variable holds a String, or is computed from one, here; on this target a String is an object that is created when the program runs, so only a string literal can be the value of a constant. Declare the variable 'static' without 'const'

static const Label kLabel = { "constant", 7 };
//CHECK:                    ^ unsupported use of a String in a static const variable
//CHECK:                    ^ the value of a static const variable holds a String, or is computed from one, here; on this target a String is an object that is created when the program runs, so only a string literal can be the value of a constant. Declare the variable 'static' without 'const'

int readLength()
{
    static const int kLength = measure("name");
//CHECK:                              ^ unsupported use of a String in a static const variable
//CHECK:                              ^ the value of a static const variable holds a String, or is computed from one, here; on this target a String is an object that is created when the program runs, so only a string literal can be the value of a constant. Declare the variable 'static' without 'const'
    return kLength;
}

int readTextLength()
{
    static const String kText = makeText();
//CHECK:                                ^ unsupported use of a String in a static const variable
//CHECK:                                ^ the value of a static const variable holds a String, or is computed from one, here; on this target a String is an object that is created when the program runs, so only a string literal can be the value of a constant. Declare the variable 'static' without 'const'
    return kText.length;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int index = outputBuffer[2];
    outputBuffer[0] = kName.length + gNames[index].length;
    outputBuffer[1] = kNames[index].length + kLabel.id + readLength() + readTextLength();
}
