// A string literal whose context asks for no string type is a `String` in a module of a
// language version before Slang 202c, and a `StringLiteral` from Slang 202c on. The test
// checks what follows from this for overload resolution and for the inference of generic
// arguments, and it checks what the two language versions share: a literal converts to the
// string type of the one parameter that it is passed to, and a literal and a `String` that
// infer one generic parameter infer `String`.

//TEST:EXECUTABLE(filecheck=LEGACY):
//TEST:EXECUTABLE(filecheck=SLANG202C):-std 202c

interface IPrintable
{
    int getTag();
}

extension String : IPrintable
{
    int getTag() { return 1; }
}

extension StringLiteral : IPrintable
{
    int getTag() { return 2; }
}

extension NativeString : IPrintable
{
    int getTag() { return 3; }
}

int tagOf<T : IPrintable>(T value)
{
    return value.getTag();
}

int pickOverload(String s)
{
    return 10;
}
int pickOverload(StringLiteral s)
{
    return 20;
}

int stringOrGeneric(String s)
{
    return 30;
}
int stringOrGeneric<T>(T t)
{
    return 40;
}

int onlyString(String s)
{
    return 50;
}

int commonTag<T : IPrintable>(T a, T b)
{
    return a.getTag() == b.getTag() ? a.getTag() : 0;
}

String readName()
{
    return String("computed");
}

export __extern_cpp int main()
{
    // The literal has the type that the language version gives it.
    // LEGACY: tagOf 1
    // SLANG202C: tagOf 2
    printf("tagOf %d\n", tagOf("depth"));

    // An explicit generic argument is a context for the literal.
    // LEGACY-NEXT: tagOf<String> 1
    // SLANG202C-NEXT: tagOf<String> 1
    printf("tagOf<String> %d\n", tagOf<String>("depth"));

    // The overload whose parameter has the type of the literal needs no conversion.
    // LEGACY-NEXT: pickOverload 10
    // SLANG202C-NEXT: pickOverload 20
    printf("pickOverload %d\n", pickOverload("x"));

    // A generic parameter takes the literal as it is before a `String` parameter converts it.
    // LEGACY-NEXT: stringOrGeneric 30
    // SLANG202C-NEXT: stringOrGeneric 40
    printf("stringOrGeneric %d\n", stringOrGeneric("x"));

    // A single candidate converts the literal in both versions.
    // LEGACY-NEXT: onlyString 50
    // SLANG202C-NEXT: onlyString 50
    printf("onlyString %d\n", onlyString("x"));

    // A `String` and a literal infer `String` for one generic parameter, in either order.
    String name = readName();
    // LEGACY-NEXT: commonTag 1 1
    // SLANG202C-NEXT: commonTag 1 1
    printf("commonTag %d %d\n", commonTag(name, "sky"), commonTag("sky", name));

    // A value of the type `String` selects the `String` overload.
    // LEGACY-NEXT: pickOverload 10
    // SLANG202C-NEXT: pickOverload 10
    printf("pickOverload %d\n", pickOverload(name));

    // A constructor call makes a string in both versions.
    var label = String("sky");
    label = readName();
    // LEGACY-NEXT: computed
    // SLANG202C-NEXT: computed
    printf("%s\n", label);
    return 0;
}
