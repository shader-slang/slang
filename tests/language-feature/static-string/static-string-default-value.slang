// The default value of a `StaticString` is the text of the empty string literal `""`: a
// variable that is declared without an initial value has it, `StaticString()` makes it, and an
// element of an array that an initializer list does not list has it. The hash code of the
// default value is therefore the hash code of `""` on every target.
//
// static-string-default-value-host.slang covers the fields of a struct and the conversions of
// the default value, which need a target where a `StaticString` is a value of the running
// program.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

int hashOfDeclared()
{
    StaticString text;
    return getStringHash(text);
}

int hashOfConstructed()
{
    StaticString text = StaticString();
    return getStringHash(text);
}

// The variable is assigned once after its declaration, so its text leads back to the literal
// of the assignment on a target that has to know the text when the program is compiled.
int hashOfAssigned()
{
    StaticString text;
    text = "north";
    return getStringHash(text);
}

// An initializer list that is shorter than the array leaves the default value in the elements
// that it does not list.
int hashOfOmittedElement()
{
    StaticString names[3] = { "first" };
    return getStringHash(names[2]);
}

//TEST_INPUT:ubuffer(data=[9 9 9 9 9], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int empty = getStringHash("");

    // CHECK: 0
    outputBuffer[0] = hashOfDeclared() - empty;
    // CHECK-NEXT: 0
    outputBuffer[1] = hashOfConstructed() - empty;
    // CHECK-NEXT: 0
    outputBuffer[2] = getStringHash(StaticString()) - empty;
    // CHECK-NEXT: 0
    outputBuffer[3] = hashOfAssigned() - getStringHash("north");
    // CHECK-NEXT: 0
    outputBuffer[4] = hashOfOmittedElement() - empty;
}
