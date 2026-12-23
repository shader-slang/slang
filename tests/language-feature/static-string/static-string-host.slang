// In host code a `String` is a string of the running program, and a `StaticString` is the text
// of a string literal. The test converts such texts to `String` and to `NativeString` and
// hashes them, where the text is a `static const` variable, a local variable, a parameter, a
// default argument or the result of a function.

//TEST:EXECUTABLE(filecheck=CHECK):

static const StaticString kTitle = "viewer";

int tag(StaticString name)
{
    return getStringHash(name);
}

String describe(StaticString name = "unnamed")
{
    return name;
}

NativeString toNative(StaticString name)
{
    return name;
}

StaticString pick(StaticString name)
{
    return name;
}

static int gCount = 0;

// The two functions below have one `return` statement, which follows a loop and a branch.
StaticString pickAfterLoop(StaticString name, int count)
{
    for (int i = 0; i < count; i++)
        gCount++;
    return name;
}

StaticString pickAfterBranch(StaticString name, bool count)
{
    if (count)
        gCount += 10;
    return name;
}

// Return `slot` followed by the digit 1 when `hash` is the hash of the expected text, and by
// the digit 0 otherwise.
int report(int slot, int hash, int expected)
{
    return slot * 10 + (hash == expected ? 1 : 0);
}

export __extern_cpp int main()
{
    // The conversion makes a string of the program, which has a length.
    String title = kTitle;
    // CHECK: viewer 6
    printf("%s %d\n", title, title.length);

    // CHECK-NEXT: 11
    printf("%d\n", report(1, tag(kTitle), getStringHash("viewer")));
    // CHECK-NEXT: 20
    printf("%d\n", report(2, tag("shadow"), getStringHash("viewer")));

    String described = describe("sky");
    // CHECK-NEXT: sky
    printf("%s\n", described);
    String defaulted = describe();
    // CHECK-NEXT: unnamed
    printf("%s\n", defaulted);

    // CHECK-NEXT: native
    printf("%s\n", toNative("native"));

    let constant = "constant";
    String copy = constant;
    // CHECK-NEXT: constant
    printf("%s\n", copy);
    // CHECK-NEXT: 31
    printf("%d\n", report(3, getStringHash(constant), getStringHash("constant")));

    // A `String` variable that is declared with a literal and not assigned afterwards is the
    // text of that literal, so it converts to `StaticString`.
    String declared = "declared";
    // CHECK-NEXT: 51
    printf("%d\n", report(5, getStringHash(declared), getStringHash("declared")));

    String picked = pick(pick("picked"));
    // CHECK-NEXT: picked
    printf("%s\n", picked);

    // The result of a function is the text that its `return` statement returns, also when the
    // function runs a loop or a branch before it.
    String looped = pickAfterLoop("looped", 3);
    String branched = pickAfterBranch("branched", true);
    // CHECK-NEXT: looped branched 13
    printf("%s %s %d\n", looped, branched, gCount);
    // CHECK-NEXT: 41
    printf("%d\n", report(4, tag(pickAfterLoop("hashed", 1)), getStringHash("hashed")));
    return 0;
}
