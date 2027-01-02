//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that a method of a COM interface can take and return a value of an empty type.
//
// Type legalization removes a value of an empty type from the functions that implement the
// method and from the calls of the method. The virtual table that the interface declares and
// the method that a call looks up lose the same parameters and results, so that the function
// of the table, the callee of a call and the function that implements the method all have one
// signature.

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

// A struct without fields. A value of this type is an empty value.
struct Empty
{
}

[COM("7C1E4A90-3B5D-4F26-9A8E-2D6F0B13C574")]
interface IAccumulator
{
    // An empty parameter between two other parameters.
    int add(int a, Empty e, int b);

    // An empty result.
    Empty touch(int amount);

    // An empty parameter and an empty result.
    Empty touchTwice(Empty e, int amount);

    // An `out` parameter of a reference type after an empty parameter. The caller releases the
    // object that the argument holds before the call, which it can only do if it knows which
    // parameter receives the argument.
    void spawn(Empty e, out IAccumulator result);

    int total();
}

class Adder : IAccumulator
{
    int sum = 0;
    int add(int a, Empty e, int b) { return a * 10 + b; }
    Empty touch(int amount)
    {
        sum += amount;
        return Empty();
    }
    Empty touchTwice(Empty e, int amount)
    {
        sum += amount * 2;
        return e;
    }
    void spawn(Empty e, out IAccumulator result) { result = new Adder(); }
    int total() { return sum; }
}

class Subtractor : IAccumulator
{
    int sum = 100;
    int add(int a, Empty e, int b) { return a * 100 + b; }
    Empty touch(int amount)
    {
        sum -= amount;
        return Empty();
    }
    Empty touchTwice(Empty e, int amount)
    {
        sum -= amount * 2;
        return e;
    }
    void spawn(Empty e, out IAccumulator result) { result = new Subtractor(); }
    int total() { return sum; }
}

// The class of the result depends on `kind`, so the calls in `run` go through the virtual
// table.
[DllExport]
export IAccumulator createAccumulator(int kind)
{
    if (kind == 0)
        return new Adder();
    return new Subtractor();
}

int run(IAccumulator accumulator)
{
    let added = accumulator.add(4, Empty(), 2);
    let touched = accumulator.touch(5);
    let touchedTwice = accumulator.touchTwice(touched, 3);

    // `spawned` holds an object before the call, and another one after it.
    IAccumulator spawned = createAccumulator(0);
    accumulator.spawn(Empty(), spawned);
    spawned.touch(1);
    return added + accumulator.total() + spawned.total();
}

void test()
{
    printf("adder %d\n", run(createAccumulator(0)));
    printf("subtractor %d\n", run(createAccumulator(1)));

    // The compiler knows the class behind this reference, and calls its methods directly.
    IAccumulator adder = new Adder();
    adder.touch(7);
    printf("direct %d\n", adder.add(1, Empty(), 2) + adder.total());
}

export __extern_cpp int main()
{
    test();
    printf("live objects %d\n", int(liveObjectCount()));
    return 0;
}
