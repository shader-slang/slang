// On a host target a `static const` variable cannot hold a `String`, which is an object that is
// made when the program runs (E41052), and it can hold a `StringLiteral`, which is a pointer to
// the bytes of a string literal. The test declares such constants: one of the type
// `StringLiteral`, a `static let` whose type is inferred from a literal, which is
// `StringLiteral` in Slang 202c, an array, and a struct that holds one.
//
// tests/diagnostics/static-const-string-host.slang covers the error for a `String` constant.

//TEST:EXECUTABLE(filecheck=CHECK):-std 202c

struct Label
{
    StringLiteral name;
    int id;
}

static const StringLiteral kTitle = "viewer";
static let kInferred = "inferred";
static const StringLiteral kNames[2] = { "first", "second" };
static const Label kLabel = { "label", 7 };

export __extern_cpp int main(int argc, NativeString* argv)
{
    // CHECK: viewer inferred
    printf("%s %s\n", kTitle, kInferred);

    // The test runs with no arguments, so `argc` is 1.
    String name = kNames[argc];
    // CHECK-NEXT: second 6
    printf("%s %d\n", name, name.length);

    // CHECK-NEXT: label 7
    printf("%s %d\n", kLabel.name, kLabel.id);

    // CHECK-NEXT: 1
    printf("%d\n", getStringHash(kInferred) == getStringHash("inferred") ? 1 : 0);
    return 0;
}
