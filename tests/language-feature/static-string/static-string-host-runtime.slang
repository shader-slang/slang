// On a host target a `StaticString` is a pointer to the bytes of a string literal, so the
// program can select one when it runs. The test selects texts with `argc`, which the compiler
// cannot know, keeps them in local variables, in a field, in an array and in a global variable,
// passes them through functions that call themselves, and converts and hashes what it selected.
// `getStringHash` of such a text is computed when the program runs, and it has to be the number
// that the compiler computes for the literal.

//TEST:EXECUTABLE(filecheck=CHECK):

struct Label
{
    StaticString name;
    int id;
}

// The last text has a byte above 0x7F, and the hash of the first one does not fit in a
// positive `int`.
static const StaticString kNames[3] = { "ground", "sky", "h\u00e9llo" };

static StaticString gCurrent = "initial";

StaticString choose(bool flag)
{
    if (flag)
        return "yes";
    return "no";
}

// Each of the two literals is a `StaticString` by itself, in every language version, so the
// conditional expression is one as well.
StaticString describe(bool lit)
{
    return lit ? "on" : "off";
}

int hashOf(StaticString name)
{
    return getStringHash(name);
}

// A function that calls itself, so its parameter is the text of no single call.
int hashAfter(StaticString name, int depth)
{
    if (depth == 0)
        return getStringHash(name);
    return hashAfter(name, depth - 1);
}

// Two functions that call each other.
int hashAfterOdd(StaticString name, int depth)
{
    if (depth == 0)
        return 0;
    return hashAfterEven(name, depth - 1);
}

int hashAfterEven(StaticString name, int depth)
{
    if (depth == 0)
        return getStringHash(name);
    return hashAfterOdd(name, depth - 1);
}

// A function that calls itself and returns the text that it was given.
StaticString passDown(StaticString name, int depth)
{
    if (depth == 0)
        return name;
    return passDown(name, depth - 1);
}

// Return `slot` followed by the digit 1 when `hash` is the expected hash, and by the digit 0
// otherwise.
int report(int slot, int hash, int expected)
{
    return slot * 10 + (hash == expected ? 1 : 0);
}

export __extern_cpp int main(int argc, NativeString* argv)
{
    // The test runs with no arguments, so `argc` is 1.
    bool flag = argc > 0;

    StaticString many = "many";
    StaticString one = "one";
    StaticString selected = flag ? many : one;

    // The conversion to `String` copies the bytes into a string of the program, which has a
    // length, and the conversion to `NativeString` is the pointer itself.
    String text = selected;
    // CHECK: many 4
    printf("%s %d\n", text, text.length);
    NativeString native = selected;
    // CHECK-NEXT: many
    printf("%s\n", native);

    // CHECK-NEXT: yes no
    printf("%s %s\n", choose(flag), choose(!flag));
    // CHECK-NEXT: on off
    printf("%s %s\n", describe(flag), describe(!flag));

    // A variable whose type is inferred from a literal holds a `StaticString`, which the
    // program can replace by another one.
    var state = "idle";
    if (flag)
        state = "busy";
    String stateText = state;
    // CHECK-NEXT: busy 4
    printf("%s %d\n", stateText, stateText.length);

    Label label;
    label.name = flag ? kNames[0] : kNames[1];
    label.id = 7;
    Label labels[2] = { label, { "other", 8 } };
    // CHECK-NEXT: ground 7 other 8
    Label left = labels[argc - 1];
    Label right = labels[argc];
    printf("%s %d %s %d\n", left.name, left.id, right.name, right.id);

    // CHECK-NEXT: sky initial
    printf("%s %s\n", kNames[argc], gCurrent);
    gCurrent = passDown(selected, 3);
    // CHECK-NEXT: many
    printf("%s\n", gCurrent);

    // CHECK-NEXT: 11 21 31 41
    printf(
        "%d %d %d %d\n",
        report(1, getStringHash(selected), getStringHash("many")),
        report(2, hashOf(kNames[argc - 1]), getStringHash("ground")),
        report(3, hashOf(kNames[argc]), getStringHash("sky")),
        report(4, hashOf(kNames[argc + 1]), getStringHash("h\u00e9llo")));
    // CHECK-NEXT: 51 61 71 80
    printf(
        "%d %d %d %d\n",
        report(5, hashAfter(kNames[argc - 1], 3), getStringHash("ground")),
        report(6, hashAfterEven(label.name, 4), getStringHash("ground")),
        report(7, hashOf(gCurrent), getStringHash("many")),
        report(8, hashOf(choose(flag)), getStringHash("no")));
    return 0;
}
