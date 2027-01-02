//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that a call of a COM method goes through the reference that the variable holds at
// the call, after the function has replaced the reference that the variable was initialized
// with: through an `out` argument, an `inout` argument, and an assignment in a loop.
//
// `Counter` prints when its deinitializer runs, so the expected output also tells that every
// replaced reference is released once, and `main` prints the number of objects that are alive
// at the end, which must be zero.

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

[COM("5B0E7C1D-3A94-4F26-8E57-1C9D2A6B4F03")]
interface ICounter
{
    int getValue();
}

[COM("9E4A2B7F-6C15-4D83-A0F9-3B8E5D1C7A42")]
interface ICounterFactory
{
    ICounter create(int value);
    void createInto(int value, out ICounter result);
    void exchange(int value, inout ICounter counter);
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

    __deinit
    {
        printf("  deinit counter %d\n", value);
    }
}

class CounterFactory : ICounterFactory
{
    int base;

    __init(int b)
    {
        base = b;
    }

    ICounter create(int value)
    {
        return new Counter(base + value);
    }

    void createInto(int value, out ICounter result)
    {
        result = new Counter(base + value);
    }

    void exchange(int value, inout ICounter counter)
    {
        counter = new Counter(counter.getValue() + value);
    }
}

[noinline]
ICounterFactory makeFactory(int base)
{
    return new CounterFactory(base);
}

[noinline]
void testOutAndInOutArguments()
{
    ICounterFactory factory = makeFactory(10);
    ICounter counter = factory.create(1);
    printf("  created %d\n", counter.getValue());
    factory.createInto(2, counter);
    printf("  out %d\n", counter.getValue());
    factory.exchange(5, counter);
    printf("  inout %d\n", counter.getValue());
}

[noinline]
void testAssignmentInLoop()
{
    ICounterFactory factory = makeFactory(20);
    ICounter counter = factory.create(0);
    printf("  created %d\n", counter.getValue());
    for (int i = 1; i <= 2; i++)
    {
        printf("  in loop %d\n", counter.getValue());
        counter = factory.create(i);
    }
}

export __extern_cpp int main()
{
    printf("out and inout arguments\n");
    testOutAndInOutArguments();
    printf("assignment in loop\n");
    testAssignmentInLoop();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
