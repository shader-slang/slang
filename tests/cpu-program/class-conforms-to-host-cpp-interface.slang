//TEST:EXECUTABLE(targets=cpp, filecheck=CHECK):

// A class conforms to an interface that requires `cpu_host_cpp`. The class has no `[require]`
// attribute, so it and its functions require `cpu_host`, which names the two targets
// `cpu_host_cpp` and `cpu_host_llvm`, while the interface exists on `cpu_host_cpp` alone. The
// requirement of a class limits it to host code and is not a statement that the class supports
// both targets, so the conformance is valid, and the program runs as host C++.
// `tests/diagnostics/class-conformance-requirement.slang` covers the rejected forms.
//
// The test runs on `cpp` only, because the interface exists on `cpu_host_cpp` alone.

[require(cpu_host_cpp)]
interface ICounter
{
    property int count { get; }
    int next();
    static int start();
}

class Counter : ICounter
{
    int value;

    __init(int v) { value = v; }

    property int count
    {
        get { return value; }
    }

    int next()
    {
        value = value + 1;
        return value;
    }

    static int start() { return 10; }
}

int advance<T : ICounter>(T counter)
{
    return counter.next() + T.start();
}

export __extern_cpp int main()
{
    Counter counter = new Counter(Counter.start());

    // `main` returns 0, and the process ends with that value.
    // CHECK: result code = 0
    // CHECK: next 11
    printf("next %d\n", counter.next());

    // CHECK: generic 22
    printf("generic %d\n", advance(counter));

    // CHECK: count 12
    printf("count %d\n", counter.count);
    return 0;
}
