//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after lowerStringType
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -line-directive-mode none

// Checks the instructions and the C++ that the compiler generates for `String` on a host
// target. `lowerStringType` replaces the type with a reference to an array object of bytes,
// a literal that is used as a `String` with a call that makes the string, and the conversions
// with calls of functions that the pass adds. A string whose bytes a `NativeString` points to
// is pinned for as long as the pointer is in use.
// `string-array-object.slang` checks that the code runs and that the counts balance.
//
// The declarations are in the order in which `computeMain` uses them, which is the order of
// the functions in the IR.

RWStructuredBuffer<int> outputBuffer;

// The pack of the arguments of `printLiterals` below is a value of the module, which comes
// before the functions in the IR. Its literals are pointers to constant bytes.
//
// IR: TypePack(NativeString, NativeString){{.*}}= makeValuePack("first", "second")

// `addPrelude` below adds this line to the start of the generated code.
//
// CPP-DAG: // prelude text of the string test

[DllImport("platform", "writeLog")]
void writeLog(NativeString text);

// A `String` parameter of a COM method is a pointer to bytes.
//
// CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL write(const char* {{[_a-zA-Z0-9]+}}) = 0;
[COM("7E2B9C54-1F6A-4D83-A0E7-3C5B8D2F6A19")]
interface ILog
{
    void write(String text);
}

// The implementation of `ILog` that `computeMain` passes to `writeTemporary`. `write` stores
// the length of the string that it receives in `outputBuffer[1]`.
class Log : ILog
{
    void write(String text)
    {
        outputBuffer[1] = text.length;
    }
}

// A literal that is returned as a `String` is a new string with as many bytes as the literal
// has, whose array has one element more, so that the bytes end with a zero byte.
//
// IR-LABEL: nameHint("makeText")
// IR: func %makeText{{.*}}: Func(RuntimeArrayObject(UInt8))
// IR: call %{{.*}}makeStringFromBytes("made", 4 : Int64)
//
// CPP-DAG: slang_allocRuntimeArrayObject<uint8_t, &{{[_a-zA-Z0-9]+}}>({{[_a-zA-Z0-9]+}} + 1LL)
[noinline]
String makeText()
{
    return "made";
}

// A field of type `String` is a reference to the array.
//
// IR-LABEL: nameHint("Label")
// IR: field(%text{{[0-9]*}}, RuntimeArrayObject(UInt8))
//
// CPP-DAG: SlangRuntimeArrayObject<uint8_t>* text_{{[0-9]+}};
struct Label
{
    String text;
    int id;
}

// The temporary string is pinned in the temp scope of the full expression, so the generated
// code releases it behind the call that receives the pointer.
//
// IR-LABEL: nameHint("logTemporary")
// IR: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// IR: [[TEXT:%[0-9a-zA-Z_]+]]{{.*}}= call %makeText()
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: NativeString{{.*}}= call %{{.*}}getNativeStringOfString([[TEXT]])
// IR: pinInTempScope([[SCOPE]], [[TEXT]])
// IR: call %writeLog([[NATIVE]])
// IR: endTempScope([[SCOPE]])
//
// CPP-LABEL: void logTemporary_0()
// CPP: writeLog_0(
// CPP-NEXT: slang_releaseRuntimeArrayObject(
[noinline]
void logTemporary()
{
    writeLog(makeText());
}

// A literal that is used as a `NativeString` is a pointer to constant bytes, so no string is
// made and nothing is pinned.
//
// IR-LABEL: nameHint("logLiteral")
// IR-NOT: makeStringFrom
// IR-NOT: pinInTempScope
// IR: call %writeLog("literal")
//
// CPP-LABEL: void logLiteral_0()
// CPP: writeLog_0("literal");
[noinline]
void logLiteral()
{
    writeLog("literal");
}

// The call of a COM method passes the pointer to the bytes of its `String` argument, and
// keeps the string alive until the method has returned.
//
// IR-LABEL: nameHint("writeTemporary")
// IR: [[TEXT:%[0-9a-zA-Z_]+]]{{.*}}= call %makeText()
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: NativeString{{.*}}= call %{{.*}}getNativeStringOfString([[TEXT]])
// IR: call {{.*}}, [[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[TEXT]])
//
// CPP-LABEL: void writeTemporary_0(
// CPP: ->write(
// CPP-NEXT: slang_releaseRuntimeArrayObject(
[noinline]
void writeTemporary(ILog log)
{
    log.write(makeText());
}

// `printf` receives a pointer to the bytes of each `String` argument, and a string that is no
// literal stays alive until the call has returned.
//
// IR-LABEL: nameHint("printText")
// IR: param [[TEXT:%[0-9a-zA-Z_]+]]{{.*}}: RuntimeArrayObject(UInt8)
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: NativeString{{.*}}= call %{{.*}}getNativeStringOfString([[TEXT]])
// IR: makeValuePack([[NATIVE]], "literal")
// IR: Printf(
// IR-NEXT: keepPinnedUntilHere([[TEXT]])
//
// CPP-LABEL: void printText_0(
// CPP: printf("%s %s\n", {{[_a-zA-Z0-9]+}}, "literal");
[noinline]
void printText(String text)
{
    printf("%s %s\n", text, "literal");
}

// The body that an import gets passes the pointer to the bytes of its `String` parameter, and
// keeps the parameter alive until the native function has returned: the parameter is a
// temporary of the caller once a `[ForceInline]` import has been inlined.
//
// IR-LABEL: nameHint("showText")
// IR: param [[TEXT:%[0-9a-zA-Z_]+]]{{.*}}: RuntimeArrayObject(UInt8)
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: NativeString{{.*}}= call %{{.*}}getNativeStringOfString([[TEXT]])
// IR: call {{.*}}([[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[TEXT]])
[DllImport("platform", "showText")]
void showText(String text);

// IR-LABEL: nameHint("lengthOf")
// IR: func %lengthOf{{.*}}: Func(Int, RuntimeArrayObject(UInt8))
[noinline]
int lengthOf(String text)
{
    return text.length;
}

// The arguments of this `printf` are all literals, so the pack of the arguments is a value of
// the module, where no code can make a string. `printf` receives a pointer to the constant
// bytes of each literal, so no string is made (see the pack at the start of the file).
//
// IR-LABEL: nameHint("printLiterals")
// IR-NOT: makeStringFrom
// IR: Printf(
//
// CPP-LABEL: void printLiterals_0()
// CPP: printf("%s %s\n", "first", "second");
[noinline]
void printLiterals()
{
    printf("%s %s\n", "first", "second");
}

// The compiler reads the text of the literal of a `getStringHash` when it generates the code,
// so the literal is no `String` value of the program: it stays the operand, and no string is
// made of it.
//
// IR-LABEL: nameHint("hashOfLiteral")
// IR-NOT: makeStringFrom
// IR: getStringHash("hashed")
//
// CPP-LABEL: int32_t hashOfLiteral_0()
// CPP: return {{[0-9]+}};
[noinline]
int hashOfLiteral()
{
    return getStringHash("hashed");
}

// The same holds for the text that `__requirePrelude` adds to the generated code.
//
// IR-LABEL: nameHint("addPrelude")
// IR-NOT: makeStringFrom
// IR: RequirePrelude("// prelude text of the string test")
[noinline]
int addPrelude()
{
    __requirePrelude("// prelude text of the string test");
    return 1;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    ILog log = new Log();
    Label label = { makeText(), 1 };
    logTemporary();
    logLiteral();
    writeTemporary(log);
    printText(label.text);
    showText(label.text);
    outputBuffer[0] = lengthOf(label.text) + label.id;
    printLiterals();
    outputBuffer[2] = hashOfLiteral() + addPrelude();
}

// The pass adds the function that makes a string of a given number of bytes to the module.
//
// IR-LABEL: nameHint("_makeStringFromBytes")
// IR: : RuntimeArrayObject(UInt8){{.*}}= allocRuntimeArrayObject(
