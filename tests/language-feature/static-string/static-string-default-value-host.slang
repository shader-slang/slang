// The default value of a `StaticString` is the text of the empty string literal `""`. On a
// host target a `StaticString` is a pointer to the bytes of a text, so a `StaticString` that
// has no value of a literal would be a null pointer, which the program cannot read. The test
// reads the default value of a variable, of `StaticString()` and of the field of a struct that
// `{}` initializes: it prints the text, converts it to `String` and to `NativeString`, and
// hashes it.

//TEST:EXECUTABLE(filecheck=CHECK):

struct Label
{
    StaticString name;
    int id;
}

// A field with an initial value keeps that value.
struct Titled
{
    StaticString title = "untitled";
    int id;
}

StaticString pickLater(bool flag)
{
    StaticString text;
    if (flag)
        text = "north";
    return text;
}

export __extern_cpp int main(int argc, NativeString* argv)
{
    // `argc` is 1, which the compiler cannot know.
    bool flag = argc > 0;
    int empty = getStringHash("");

    // CHECK: [] 0 0
    StaticString declared;
    String copy = declared;
    printf("[%s] %d %d\n", declared, copy.length, getStringHash(declared) - empty);

    // CHECK-NEXT: [] 0
    NativeString native = declared;
    printf("[%s] %d\n", native, native.length);

    // CHECK-NEXT: [] 0
    StaticString constructed = StaticString();
    printf("[%s] %d\n", constructed, getStringHash(constructed) - empty);

    // CHECK-NEXT: [] 0 0
    Label label = {};
    printf("[%s] %d %d\n", label.name, label.id, getStringHash(label.name) - empty);

    // CHECK-NEXT: [untitled]
    Titled titled = {};
    printf("[%s]\n", titled.title);

    // CHECK-NEXT: [north] []
    printf("[%s] [%s]\n", pickLater(flag), pickLater(!flag));

    return 0;
}
