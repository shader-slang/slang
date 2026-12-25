//TEST:EXECUTABLE(targets=cpu+llvm):

// A class-typed value refers to an object, so reading or writing one of its fields accesses that
// object. The compiler must keep such accesses in order with calls that can access the same
// object, and must not treat a write through a parameter as a write to a local copy.

class Counter
{
    int value;

    __init(int v) { value = v; }
}

// The caller observes this write, so the call must not be removed.
[noinline]
void setValue(Counter counter, int v)
{
    counter.value = v;
}

// The read happens before the call that overwrites the field.
[noinline]
int readThenSet(Counter counter)
{
    Counter alias = counter;
    int before = alias.value;
    setValue(counter, 5);
    return before;
}

export __extern_cpp int main()
{
    Counter counter = new Counter(1);
    setValue(counter, 3);
    printf("after write through parameter: %d\n", counter.value);
    printf("read before call: %d\n", readThenSet(counter));
    printf("after call: %d\n", counter.value);
    return 0;
}
