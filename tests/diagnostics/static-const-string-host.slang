//TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(diag=COMPUTED):-target host-cpp -stage compute -entry computeMain -DCOMPUTED
//TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry computeMain -std 202c

// On a host target a `String` is an object that is created when the program runs. A constant is
// no storage: no code retains or releases what it holds, and its value is repeated at each use.
// A `static const` variable whose type holds a `String` is therefore an error, also when its
// value is a literal. A variable that is `static` without `const` is storage, and accepted, and
// so is a `static const` variable of the type `StaticString`, which is a pointer to the bytes
// of a literal: static-string-host-static-const.slang covers those.
//
// A constant whose type holds no `String` can still be computed from one, and the type of a
// constant in a generic can be a type parameter. The compiler reports those once the code is
// specialized, which the run with `COMPUTED` checks: it leaves out the constants above, whose
// errors end the compilation before that.
//
// The third run compiles the module as Slang 202c, in which a string literal without context
// is a `StaticString`. The declared type `String` is the context of each literal below, so the
// constants hold `String`s as before, and they are the same errors.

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

NativeString nativeText()
{
    return "native";
}

static String gNames[2] = { "first", "second" };

#ifndef COMPUTED

static const String kName = "name";
//CHECK:            ^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:            ^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
static const String kNames[2] = { "first", "second" };
//CHECK:            ^^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:            ^^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
static const Label kLabel = { "constant", 7 };
//CHECK:           ^^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:           ^^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
static const Optional<String> kMissing = none;
//CHECK:                      ^^^^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:                      ^^^^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'

// A constant of a generic type is a constant of each specialization.
struct Table<T>
{
    static const String kTitle = "table";
//CHECK:                ^^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:                ^^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
}

int readTextLength()
{
    static const String kText = makeText();
//CHECK:                ^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:                ^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
    return kText.length;
}

int readNativeTextLength()
{
    static const String kNative = nativeText();
//CHECK:                ^^^^^^^ a static const variable cannot hold a String or be computed from one
//CHECK:                ^^^^^^^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
    return kNative.length;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int index = outputBuffer[2];
    outputBuffer[0] = kName.length + gNames[index].length + Table<int>.kTitle.length;
    outputBuffer[1] = kNames[index].length + kLabel.id + readTextLength();
    outputBuffer[3] = readNativeTextLength();
    if (let text = kMissing)
        outputBuffer[4] = text.length;
}

#else

interface IMake
{
    static This make();
}

extension String : IMake
{
    static String make() { return "made"; }
}

// The type of `first` is a type parameter, which is `String` in `Registry<String>`.
struct Registry<T : IMake>
{
    static const T first = T.make();
//COMPUTED:                      ^ a static const variable cannot hold a String or be computed from one
//COMPUTED:                      ^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
}

int readLength()
{
    static const int kLength = measure("name");
//COMPUTED:                           ^ a static const variable cannot hold a String or be computed from one
//COMPUTED:                           ^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
    return kLength;
}

// The call of `nativeText` takes and gives no `String`, so it runs once, and the string is made
// from the pointer that the call gives. `getLength` is an instruction and not a call.
int readNativeLength()
{
    static const int64_t kNativeLength = String(nativeText()).getLength();
//COMPUTED:                                    ^ a static const variable cannot hold a String or be computed from one
//COMPUTED:                                    ^ Give the variable the type 'StaticString' if its text is a string literal, or declare it 'static' without 'const'
    return int(kNativeLength);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int index = outputBuffer[2];
    outputBuffer[0] = gNames[index].length + readLength() + Registry<String>.first.length;
    outputBuffer[1] = readNativeLength();
}

#endif
