//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that a method of a class can convert an object of its own class to a COM interface
// that the class implements. The witness table of the class for the interface holds the method,
// and the conversion in the body of the method refers to that same witness table, so the two
// refer to each other when the C++ emitter orders the definitions of the module.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

[COM("5E3A9C41-7B2D-4F60-8A15-D9C4E7B1F026")]
interface ICounter
{
    int getValue();
    ICounter clone();
    ICounter self();
    ICounter next();
}

class Counter : ICounter
{
    int value;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }

    // Converts a new object of the class.
    ICounter clone()
    {
        return new Counter(value + 1);
    }

    // Converts the object that the method is called on.
    ICounter self()
    {
        return this;
    }

    // Calls a function that converts an object of the class.
    ICounter next()
    {
        return makeCounter(value + 10);
    }
}

[noinline]
ICounter makeCounter(int value)
{
    return new Counter(value);
}

[noinline]
void test()
{
    ICounter counter = makeCounter(1);
    ICounter clone = counter.clone();
    ICounter self = clone.self();
    ICounter next = self.next();
    printf("counter %d\n", counter.getValue());
    printf("clone %d\n", clone.getValue());
    printf("self %d\n", self.getValue());
    printf("next %d\n", next.getValue());
}

export __extern_cpp int main()
{
    test();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
