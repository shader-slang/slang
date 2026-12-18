// The value of a `StringLiteral` is the text of a string literal, and in code for a target
// that has no strings at run time a `String` is such a text as well. A shader target has no
// form for the value, so each use has to lead back to one literal. The test passes both types
// through a `static const` variable, a local variable, a parameter, a default argument and the
// result of a function, and checks that `getStringHash` reads the text of the literal that
// each of them leads back to.
//
// The test runs for every target, and once more as a module of Slang 202c, in which
// `let local = "albedo";` declares a `StringLiteral` and not a `String`.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type -xslang -DSLANG202C=1

#if defined(SLANG202C)
#language 202c
#endif

static const StringLiteral kStage = "lighting";
static const String kLegacyStage = "legacy";

int tag(StringLiteral name)
{
    return getStringHash(name);
}

int tagOrDefault(StringLiteral name = "default")
{
    return getStringHash(name);
}

StringLiteral pick(StringLiteral name)
{
    return name;
}

int legacyTag(String name)
{
    return getStringHash(name);
}

String legacyPick(String name)
{
    return name;
}

int nested(StringLiteral name)
{
    return tag(pick(name));
}

// Return `slot` followed by the digit 1 when `hash` is the hash of the expected text, and by
// the digit 0 otherwise, so that each line of the output is different from the others.
int report(int slot, int hash, int expected)
{
    return slot * 10 + (hash == expected ? 1 : 0);
}

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

// The two functions below have one `return` statement, which follows a loop and a branch that
// write to the last element of the buffer.
StringLiteral pickAfterLoop(StringLiteral name, int count)
{
    for (int i = 0; i < count; i++)
        outputBuffer[14] += 1;
    return name;
}

String legacyPickAfterBranch(String name, bool count)
{
    if (count)
        outputBuffer[14] += 10;
    return name;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    let local = "albedo";

    // CHECK: {{^}}11{{$}}
    outputBuffer[0] = report(1, tag(kStage), getStringHash("lighting"));
    // CHECK-NEXT: {{^}}21{{$}}
    outputBuffer[1] = report(2, tag("shadow"), getStringHash("shadow"));
    // CHECK-NEXT: {{^}}31{{$}}
    outputBuffer[2] = report(3, tag(local), getStringHash("albedo"));
    // CHECK-NEXT: {{^}}41{{$}}
    outputBuffer[3] = report(4, tagOrDefault(), getStringHash("default"));
    // CHECK-NEXT: {{^}}51{{$}}
    outputBuffer[4] = report(5, nested("normal"), getStringHash("normal"));

    // A `String` parameter, result and constant is a string constant in this code, and it
    // converts to `StringLiteral` and back.
    // CHECK-NEXT: {{^}}61{{$}}
    outputBuffer[5] = report(6, legacyTag("depth"), getStringHash("depth"));
    // CHECK-NEXT: {{^}}71{{$}}
    outputBuffer[6] = report(7, legacyTag(kStage), getStringHash("lighting"));
    // CHECK-NEXT: {{^}}81{{$}}
    outputBuffer[7] = report(8, tag(kLegacyStage), getStringHash("legacy"));
    // CHECK-NEXT: {{^}}91{{$}}
    outputBuffer[8] = report(9, tag(legacyPick(pick("mixed"))), getStringHash("mixed"));
    // CHECK-NEXT: {{^}}101{{$}}
    outputBuffer[9] = report(10, getStringHash(kLegacyStage), getStringHash("legacy"));

    // Two different texts have different hashes here, so the lines above do not pass because
    // every hash is the same number.
    // CHECK-NEXT: {{^}}110{{$}}
    outputBuffer[10] = report(11, tag("shadow"), getStringHash("lighting"));
    // CHECK-NEXT: {{^}}121{{$}}
    outputBuffer[11] = report(12, getStringHash(local), getStringHash("albedo"));

    // The result of a function has the text that its one `return` statement returns, also
    // when the function runs a loop or a branch before it.
    // CHECK-NEXT: {{^}}131{{$}}
    outputBuffer[12] = report(13, tag(pickAfterLoop("looped", 3)), getStringHash("looped"));
    // CHECK-NEXT: {{^}}141{{$}}
    outputBuffer[13] =
        report(14, getStringHash(legacyPickAfterBranch("branched", true)), getStringHash("branched"));
    // CHECK-NEXT: {{^}}13{{$}}
}
