//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that type legalization reaches the functions whose type mentions a COM interface.
//
// The compiler removes the values of empty types and rewrites every use of them. One such
// value is the empty pack of arguments of a `printf` call that has only a format string, and
// another is a value of a struct without fields. All uses of an empty value in a module can
// share one instruction, so a function that legalization skips keeps a use of an instruction
// that the other functions no longer need, and that the compiler then removes.

[COM("3F6B1C52-9E0A-4B7D-8C14-5A2E7D9F0B63")]
interface ICounter
{
    int getValue();
}

class Counter : ICounter
{
    int value;
    __init(int v) { value = v; }
    int getValue() { return value; }
}

// A struct without fields. A value of this type is an empty value.
struct Tag
{
}

// The result of `makeCounter` is a reference to a COM interface.
[noinline]
ICounter makeCounter(int value)
{
    printf("make counter\n");
    return new Counter(value);
}

// The parameter of `readCounter` is a reference to a COM interface.
[noinline]
int readCounter(ICounter counter)
{
    printf("read counter\n");
    return counter.getValue();
}

// The parameter of `readNative` is a native reference to a COM interface.
[noinline]
int readNative(NativeRef<ICounter> native)
{
    printf("read native\n");
    return 1;
}

// `readTagged` takes an empty value next to the reference to a COM interface.
[noinline]
int readTagged(ICounter counter, Tag tag)
{
    return counter.getValue() + 1;
}

export __extern_cpp int main()
{
    ICounter counter = makeCounter(7);
    printf("value %d\n", readCounter(counter));
    printf("native %d\n", readNative(NativeRef<ICounter>(counter)));
    printf("tagged %d\n", readTagged(counter, Tag()));
    return 0;
}
