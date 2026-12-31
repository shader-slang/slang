// A string literal whose context asks for no string type is a `StaticString`, in every
// language version. The test checks what follows from this for overload resolution and for
// the inference of generic arguments: an overload or a generic parameter takes the literal as
// a `StaticString` before a `String` parameter converts it, a literal converts to the string
// type of the one parameter that it is passed to, and a literal and a `String` that infer one
// generic parameter infer `String`.

//TEST:EXECUTABLE(filecheck=CHECK):
//TEST:EXECUTABLE(filecheck=CHECK):-std 202c

interface IPrintable
{
    int getTag();
}

extension String : IPrintable
{
    int getTag() { return 1; }
}

extension StaticString : IPrintable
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
int pickOverload(StaticString s)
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

int nativeOrGeneric(NativeString s)
{
    return 60;
}
int nativeOrGeneric<T>(T t)
{
    return 70;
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
    // The literal is a `StaticString`.
    // CHECK: tagOf 2
    printf("tagOf %d\n", tagOf("depth"));

    // An explicit generic argument is a context for the literal.
    // CHECK-NEXT: tagOf<String> 1
    printf("tagOf<String> %d\n", tagOf<String>("depth"));

    // The overload whose parameter has the type of the literal needs no conversion.
    // CHECK-NEXT: pickOverload 20
    printf("pickOverload %d\n", pickOverload("x"));

    // A generic parameter takes the literal as it is before a `String` parameter converts it.
    // CHECK-NEXT: stringOrGeneric 40
    printf("stringOrGeneric %d\n", stringOrGeneric("x"));

    // A single candidate converts the literal.
    // CHECK-NEXT: onlyString 50
    printf("onlyString %d\n", onlyString("x"));

    // A `String` and a literal infer `String` for one generic parameter, in either order.
    String name = readName();
    // CHECK-NEXT: commonTag 1 1
    printf("commonTag %d %d\n", commonTag(name, "sky"), commonTag("sky", name));

    // A value of the type `String` selects the `String` overload.
    // CHECK-NEXT: pickOverload 10
    printf("pickOverload %d\n", pickOverload(name));

    // A literal that a cast has made a `String` converts as a value of the type `String` does,
    // which a `NativeString` parameter takes at no cost. A literal by itself is a
    // `StaticString`, which the generic parameter takes as it is.
    // CHECK-NEXT: nativeOrGeneric 60 60 70
    printf(
        "nativeOrGeneric %d %d %d\n",
        nativeOrGeneric((String)"x"),
        nativeOrGeneric(name),
        nativeOrGeneric("x"));

    // A constructor call makes a string.
    var label = String("sky");
    label = readName();
    // CHECK-NEXT: computed
    printf("%s\n", label);
    return 0;
}
