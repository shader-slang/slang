//TEST:EXECUTABLE(filecheck=CHECK):

// Checks `String` on a host target, where a string is a counted reference to an array object
// that holds its bytes and a zero byte behind them, and the empty string is the null reference.
// Each case prints what it read, and `main` prints the number of objects that are still alive
// after each case, which must be zero.
//
// `string-array-object-ir.slang` checks the instructions that the compiler generates.

// Returns the number of class instances and array objects that are alive. A string with at
// least one byte is one array object, and the empty string is none.
int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// Returns a new string, so each call adds one array object until its result is released.
[noinline]
String makeText()
{
    return "made";
}

// A struct with a string field. A copy of a `Label` shares the array of its `text`.
struct Label
{
    String text;
    int id;
}

// A class with a string field. A `Box` is one object and refers to the array of its `text`.
class Box
{
    String text;
    __init(String t) { text = t; }
}

// Prints `text` and the live count, which shows whether the string that `text` points into is
// alive during the call.
void printNative(NativeString text)
{
    printf("%s (live %d)\n", text, int(liveObjectCount()));
}

// A COM interface whose method takes a `String`, which a call passes as a pointer to bytes.
[COM("5A3F7D10-64C2-4E0B-9B1E-0C5D8A2F3E71")]
interface IPrinter
{
    int print(String text);
}

// Implements `IPrinter`. Its `print` receives a string of its own, a copy of the caller's bytes.
class Printer : IPrinter
{
    int print(String text)
    {
        printf("%s (live %d)\n", text, int(liveObjectCount()));
        return text.length;
    }
}

// Makes a `Printer`. The caller cannot tell which class implements the interface, so its calls
// go through the methods of the interface.
void makePrinter(out IPrinter printer)
{
    printer = new Printer();
}

// A native function that returns a pointer to constant bytes.
[DllExport]
export NativeString nativeGreeting(int id)
{
    if (id == 0)
        return "zero";
    return "greeting";
}

[DllImport("", "nativeGreeting")]
NativeString nativeGreetingImported(int id);

// A native function that prints its argument and the live count, which shows whether the
// caller's string is alive while the function runs.
[DllExport]
export void consumeNative(NativeString text)
{
    printf("%s (live %d)\n", text, int(liveObjectCount()));
}

// An import that takes a `String` and is inlined into its caller.
[ForceInline]
[DllImport("", "consumeNative")]
void consumeInlined(String text);

// Returns the length of `text`. The function is not inlined, so the caller passes a string.
[noinline]
int lengthOf(String text)
{
    return text.length;
}

// A string value has a length, and `printf` reads its bytes. No string is made for a literal
// that `printf` reads.
void testValue()
{
    String text = makeText();
    printf("%s %d %d (live %d)\n", text, text.length, int(text.getLength()), int(liveObjectCount()));

    printf("%s (live %d)\n", "literal", int(liveObjectCount()));
    printf("%d\n", "literal".length);

    // A zero byte in a literal is a byte of the string like any other. A `NativeString` ends
    // in front of its first zero byte, so the string made from one does too.
    NativeString native = "a\0b";
    String copy = native;
    printf("%d %d %d\n", "a\0b".length, lengthOf("a\0b"), lengthOf(copy));
}

// The empty string has no array object, however it is made.
void testEmpty()
{
    String made = String();
    String literal = "";
    String native = NativeString("");
    printf("[%s] %d [%s] %d [%s] %d (live %d)\n",
        made, made.length,
        literal, literal.length,
        native, native.length,
        int(liveObjectCount()));
}

// A `NativeString` converts to a `String` by copying, and a `String` to a `NativeString` by
// pointing into the string, which stays alive for as long as the language promises the pointer.
void testConversion()
{
    // A `String` made from a `NativeString` is a copy of its bytes.
    NativeString native = "native";
    String copy = native;
    printf("%s %d\n", copy, copy.length);

    // The pointer to the bytes of a string is valid until the full expression that converts the
    // string has been evaluated, so the temporary string outlives the call that receives it.
    printNative(makeText());
    printf("after the call: live %d\n", int(liveObjectCount()));

    // An import that returns a `NativeString` returns the pointer and makes no string.
    printNative(nativeGreetingImported(1));
}

// An import that takes a `String` passes a pointer to its bytes. Once the import is inlined, its
// parameter is the caller's temporary string, which stays alive until the native call returns.
void testInlinedImport()
{
    consumeInlined(makeText());
}

// A string in a struct, a class, an array or an `Optional` is counted like any other reference
// there, so every array object is released when the last value that refers to it is gone.
void testAggregates()
{
    Label label = { "label", 3 };
    Box box = new Box("boxed");
    String texts[2] = { "first", "second" };
    Optional<String> maybe = makeText();
    printf("%s %d %s %s %s\n", label.text, label.id, box.text, texts[0], texts[1]);
    if (let text = maybe)
        printf("%s\n", text);

    // Copying a string copies the reference, so `label` and `copy` share one array, which is
    // the only object that is still in use here.
    Label copy = label;
    printf("%s (live %d)\n", copy.text, int(liveObjectCount()));
}

static const String kName = "name";
static const Label kLabel = { "constant", 7 };
static const String kNames[2] = { "first", "second" };

// Returns one string of a constant array, which leaves the other one to be released here.
String pickName(int index)
{
    return kNames[index];
}

// A constant is no storage, so the strings of a constant are made where it is used, and the
// code that uses it releases them. The only argument of the second `printf` is a constant, so
// the pack of its arguments is a value of the module as the constants are.
void testConstants()
{
    printf("%s %d\n", kName, kName.length);
    printf("%s\n", kName);
    Label label = kLabel;
    printf("%s %d\n", label.text, label.id);
    String picked = pickName(1);
    printf("%s (live %d)\n", picked, int(liveObjectCount()));
}

// A call of a COM method passes the bytes of the temporary string to the method, which makes
// its own string of them, so the printer and both strings are alive while the method runs.
void testCom()
{
    IPrinter printer;
    makePrinter(printer);
    int length = printer.print(makeText());
    printf("%d\n", length);
}

export __extern_cpp int main()
{
    // CHECK: made 4 4 (live 1)
    // CHECK-NEXT: literal (live 0)
    // CHECK-NEXT: 7
    // CHECK-NEXT: 3 3 1
    // CHECK-NEXT: live 0
    testValue();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: [] 0 [] 0 [] 0 (live 0)
    // CHECK-NEXT: live 0
    testEmpty();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: native 6
    // CHECK-NEXT: made (live 1)
    // CHECK-NEXT: after the call: live 0
    // CHECK-NEXT: greeting (live 0)
    // CHECK-NEXT: live 0
    testConversion();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: made (live 1)
    // CHECK-NEXT: live 0
    testInlinedImport();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: label 3 boxed first second
    // CHECK-NEXT: made
    // CHECK-NEXT: label (live 1)
    // CHECK-NEXT: live 0
    testAggregates();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: name 4
    // CHECK-NEXT: name
    // CHECK-NEXT: constant 7
    // CHECK-NEXT: second (live 1)
    // CHECK-NEXT: live 0
    testConstants();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: made (live 3)
    // CHECK-NEXT: 4
    // CHECK-NEXT: live 0
    testCom();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
