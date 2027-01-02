//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):
//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK): -O2

// Checks `String` on both back ends that generate host code, where a string is a counted
// reference to an array object that holds its bytes and a zero byte behind them, and the empty
// string is the null reference. Each case prints what it read, and `main` prints the number of
// objects that are still alive after each case, which must be zero.
//
// `slang-test` builds a test without optimization unless the line asks for it, so the second
// line is the one that lets the optimizer of the back end rearrange the reference counting.
//
// `tests/cpu-program/string-array-object.slang` checks the same rules together with strings
// that cross a native boundary: an argument of a COM method, and the arguments and results of
// `[DllImport]` and `[DllExport]` functions. The LLVM back end has neither COM interfaces nor
// `[DllImport]` functions yet, so this test has the cases that stay inside the program.

__extern_cpp int64_t _slang_rt_get_live_object_count();

// Returns the number of class instances and array objects that are alive. A string with at
// least one byte is one array object, and the empty string is none.
int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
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

// Returns the length of `text`. The function is not inlined, so the caller passes a string.
[noinline]
int lengthOf(String text)
{
    return text.length;
}

// Returns the byte of `text` at `index`, read through the pointer to its bytes. The index that
// equals the length of `text` gives the zero byte behind the bytes of the string.
[noinline]
int byteOf(String text, int index)
{
    let bytes = (uint8_t*)NativeString(text).getBuffer();
    return int(bytes[index]);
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
}

// The bytes of a string are the bytes of the text that it was made from, whether that is a
// literal or a `NativeString`.
void testBytes()
{
    NativeString native = "native";
    String copy = native;
    printf("%d %d\n", byteOf("made", 0), byteOf(copy, 0));

    // The bytes behind a zero byte of a literal are bytes of the string as well, and the byte
    // behind the last one is zero. A `NativeString` ends in front of its first zero byte, so
    // the string made from one has the zero byte that ends it behind the bytes in front.
    String embedded = "a\0b";
    NativeString nativeEmbedded = "a\0b";
    String embeddedCopy = nativeEmbedded;
    printf(
        "%d %d %d %d, %d %d\n",
        byteOf(embedded, 0),
        byteOf(embedded, 1),
        byteOf(embedded, 2),
        byteOf(embedded, 3),
        byteOf(embeddedCopy, 0),
        byteOf(embeddedCopy, 1));

    // A character outside ASCII is the bytes of its UTF-8 encoding, and the length of a string
    // counts bytes: `é` is the two bytes 195 and 169.
    String accented = "é!";
    NativeString nativeAccented = "é!";
    String accentedCopy = nativeAccented;
    printf(
        "%d %d %d %d %d, %d %d %d %d %d\n",
        lengthOf(accented),
        byteOf(accented, 0),
        byteOf(accented, 1),
        byteOf(accented, 2),
        byteOf(accented, 3),
        lengthOf(accentedCopy),
        byteOf(accentedCopy, 0),
        byteOf(accentedCopy, 1),
        byteOf(accentedCopy, 2),
        byteOf(accentedCopy, 3));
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

// The arguments of this `printf` are all literals, so the pack of the arguments is a value of
// the module, which is copied into this function, and no string is made of a literal.
void testLiteralArguments()
{
    printf("%s %s\n", "all", "literals");
}

// Returns a string that depends on `index`.
[noinline]
String pickText(int index)
{
    if (index == 0)
        return "zero";
    return "other";
}

// Assigning a string releases the array that the variable held before, so one array is alive
// in each iteration of the loop.
void testAssignment()
{
    String text = "first";
    for (int i = 0; i < 3; i++)
    {
        printf("%s %d, ", text, int(liveObjectCount()));
        text = pickText(i);
    }
    printf("%d\n", text.length);
}

// Returns the string of `makeText`, without an instruction on a string of its own.
[noinline]
String wrapText()
{
    return makeText();
}

// Each call of a function that returns a string returns a reference that the caller releases,
// so a loop that calls one in each iteration makes a string in each iteration, and one array
// is alive at a time. The functions are free of side effects for the passes that run while a
// string is a value, and the back end must not conclude from that that it can call
// `wrapText` once for the whole loop.
void testCallInLoop()
{
    for (int i = 0; i < 3; i++)
    {
        String text = wrapText();
        printf("%s %d, ", text, int(liveObjectCount()));
    }
    printf("%d\n", int(liveObjectCount()));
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
    // CHECK-NEXT: live 0
    testConversion();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: 109 110
    // CHECK-NEXT: 97 0 98 0, 97 0
    // CHECK-NEXT: 3 195 169 33 0, 3 195 169 33 0
    // CHECK-NEXT: live 0
    testBytes();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: label 3 boxed first second
    // CHECK-NEXT: made
    // CHECK-NEXT: label (live 1)
    // CHECK-NEXT: live 0
    testAggregates();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: all literals
    // CHECK-NEXT: live 0
    testLiteralArguments();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: first 1, zero 1, other 1, 5
    // CHECK-NEXT: live 0
    testAssignment();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: made 1, made 1, made 1, 0
    // CHECK-NEXT: live 0
    testCallInLoop();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
