//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-output-using-type

// On the LLVM target a `String` and a `NativeString` are pointers. The result of a function
// that `throws` holds such a value in a field of its own type.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

enum NameError
{
    Negative,
    TooLarge,
}

[noinline]
String nameOf(int index) throws NameError
{
    if (index < 0)
        throw NameError.Negative;
    if (index > 1)
        throw NameError.TooLarge;
    if (index == 0)
        return "zero";
    return "three";
}

[noinline]
NativeString nativeNameOf(int index) throws NameError
{
    if (index < 0)
        throw NameError.Negative;
    if (index > 1)
        throw NameError.TooLarge;
    if (index == 0)
        return "eleven";
    return "seventeen";
}

int lengthOf(NativeString name)
{
    return name.getLength();
}

// Returns the length of the name, or a negative number that tells which error was thrown.
int nameLength(int index)
{
    do
    {
        let name = try nameOf(index);
        return lengthOf(name);
    }
    catch (error : NameError)
    {
        return -1 - int(error);
    }
}

int nativeNameLength(int index)
{
    do
    {
        let name = try nativeNameOf(index);
        return lengthOf(name);
    }
    catch (error : NameError)
    {
        return -1 - int(error);
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int base = int(dispatchThreadID.x);

    // CHECK: 4
    outputBuffer[0] = nameLength(base);
    // CHECK-NEXT: 5
    outputBuffer[1] = nameLength(base + 1);
    // CHECK-NEXT: -1
    outputBuffer[2] = nameLength(base - 1);
    // CHECK-NEXT: -2
    outputBuffer[3] = nameLength(base + 2);

    // CHECK-NEXT: 6
    outputBuffer[4] = nativeNameLength(base);
    // CHECK-NEXT: 9
    outputBuffer[5] = nativeNameLength(base + 1);
    // CHECK-NEXT: -1
    outputBuffer[6] = nativeNameLength(base - 1);
    // CHECK-NEXT: -2
    outputBuffer[7] = nativeNameLength(base + 2);
}
