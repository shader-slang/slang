//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute

// The value of a `StaticString` is always the text of a string literal. On a host target a
// `String` is a string of the running program, which is no such text, so its conversion to
// `StaticString` is an error (E41051). A `String` parameter is such a string, also when every
// call passes a literal.
//
// static-string-host-runtime.slang covers the `StaticString` that is selected when the program
// runs, which a host target converts and hashes.

RWStructuredBuffer<uint> outputBuffer;
uniform int sel;

int hashOfString(String name)
{
    StaticString constant = name;
//CHECK:                    ^^^^ cannot convert 'String' to 'StaticString'
//CHECK:                    ^^^^ a 'String' that the program computes cannot be converted to 'StaticString'
    return getStringHash(constant);
}

[numthreads(1, 1, 1)]
void main()
{
    String computed = sel > 0 ? String("aaa") : String("bbb");
    StaticString constant = computed;
//CHECK:                    ^^^^^^^^ cannot convert 'String' to 'StaticString'
//CHECK:                    ^^^^^^^^ a 'String' that the program computes cannot be converted to 'StaticString'
    outputBuffer[0] = getStringHash(constant);

    outputBuffer[1] = hashOfString("literal");

    // A variable whose type is inferred from a literal holds a `StaticString`, in every
    // language version, so a `String` cannot be assigned to it.
    var name = "sky";
    name = computed;
//CHECK:   ^^^^^^^^ cannot convert 'String' to 'StaticString'
//CHECK:   ^^^^^^^^ a 'String' that the program computes cannot be converted to 'StaticString'
    outputBuffer[2] = getStringHash(name);
}
