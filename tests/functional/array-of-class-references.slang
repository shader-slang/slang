// Verify that `generate`, `map`, and the generating initializer build arrays whose elements are
// class references. An array of class references has no default value, so each operation must
// produce the whole array at once. An array of at most 8 elements is built with one statement
// per element and a larger one with a loop, so the test builds arrays of both kinds. `main` also
// prints the number of class instances that are still alive at the end, which must be zero.

//TEST:EXECUTABLE(targets=cpu+llvm):-experimental-feature

import slang.functional;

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

// A reference-counted object that holds one integer.
class Counter
{
    int value;

    __init(int v)
    {
        value = v;
    }
}

// Returns the sum of the integers that `counters` hold.
int sum<let N : int>(Array<Counter, N> counters)
{
    int result = 0;
    for (int i = 0; i < N; ++i)
        result += counters[i].value;
    return result;
}

Counter addThousand(Counter counter)
{
    return new Counter(counter.value + 1000);
}

// Builds every array in a generic function, where the element type is not yet known to be a
// class when the function is checked.
int sumOfGenerated<T, F : IFunc<T, int>, G : IFunc<int, T>>(F makeElement, G valueOf)
{
    let elements = Array<T, 3>.generate(makeElement);
    let values = elements.map(valueOf);
    return values[0] + values[1] + values[2];
}

int run()
{
    int base = 100;
    Array<Counter, 4> generated =
        Array<Counter, 4>.generate((int index) => new Counter(base + index));
    Array<Counter, 4> initialized = Array<Counter, 4>((int index) => new Counter(index));
    let mappedByLambda = generated.map((Counter counter) => new Counter(counter.value * 2));
    let mappedByFunction = initialized.map(addThousand);
    let values = generated.map((Counter counter) => counter.value);
    let generatedInLoop = Array<Counter, 12>.generate((int index) => new Counter(base + index));
    Array<Counter, 12> initializedInLoop = Array<Counter, 12>((int index) => new Counter(index));
    let mappedInLoop = generatedInLoop.map(addThousand);

    printf("generated: %d\n", sum(generated));
    printf("initialized: %d\n", sum(initialized));
    printf("mapped by lambda: %d\n", sum(mappedByLambda));
    printf("mapped by function: %d\n", sum(mappedByFunction));
    printf("mapped to values: %d %d %d %d\n", values[0], values[1], values[2], values[3]);
    printf("generated in a loop: %d\n", sum(generatedInLoop));
    printf("initialized in a loop: %d\n", sum(initializedInLoop));
    printf("mapped in a loop: %d\n", sum(mappedInLoop));
    printf(
        "generic: %d\n",
        sumOfGenerated<Counter>(
            (int index) => new Counter(index + 7),
            (Counter counter) => counter.value));
    return 0;
}

export __extern_cpp int main()
{
    run();
    printf("live objects: %d\n", (int)liveObjectCount());
    return 0;
}
