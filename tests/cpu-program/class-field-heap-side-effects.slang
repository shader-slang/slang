//TEST:EXECUTABLE(targets=cpu+llvm):

// A class reference gives access to an object that other references share, so the optimizer
// must treat a reference like a pointer: an access through it can be observed outside the
// function that performs it, and a call that receives it can read or write the object.

class Counter
{
    int value;

    __init(int v) { value = v; }
}

[noinline]
int readValue(Counter c)
{
    return c.value;
}

// `readValue` has no side effects, but it reads `c.value`, so the first store is observable and
// must not be removed as a store that the second store overwrites.
[noinline]
int writeReadWrite(Counter c)
{
    c.value = 1;
    int r = readValue(c);
    c.value = 2;
    return r;
}

struct Holder
{
    Counter counter;
}

[noinline]
int readHeld(Holder h)
{
    return h.counter.value;
}

// A struct that holds a class reference gives the callee the same access to the object as the
// reference itself, so the first store is observable here too.
[noinline]
int writeReadWriteHeld(Holder h)
{
    h.counter.value = 3;
    int r = readHeld(h);
    h.counter.value = 4;
    return r;
}

interface IReader
{
    int read();
}

class ReadableCounter : IReader
{
    int value;

    __init(int v) { value = v; }

    int read() { return value; }
}

[noinline]
int readThroughInterface(IReader reader)
{
    return reader.read();
}

// An existential value can hold a class reference, so a call that receives one can read the
// object as well.
[noinline]
int writeReadWriteThroughInterface(ReadableCounter c)
{
    c.value = 5;
    int r = readThroughInterface(c);
    c.value = 6;
    return r;
}

static Counter gShared = new Counter(0);

[noinline]
int readShared()
{
    return gShared.value;
}

// The call receives no arguments, but it reads the same object through a global, so the first
// store is observable.
[noinline]
int writeReadWriteThroughGlobal(Counter c)
{
    c.value = 7;
    int r = readShared();
    c.value = 8;
    return r;
}

[noinline]
Counter identity(Counter c)
{
    return c;
}

// The loop writes an object that the caller can see through its own reference, so the loop is
// not dead even though nothing in this function reads the result.
[noinline]
void addInLoop(Counter counter, int n)
{
    Counter c = identity(counter);
    for (int i = 0; i < n; i++)
        c.value += i;
}

export __extern_cpp int main()
{
    Counter counter = new Counter(0);
    printf("value seen by call: %d\n", writeReadWrite(counter));
    printf("value after second store: %d\n", counter.value);

    Holder holder = Holder(counter);
    printf("value seen through struct: %d\n", writeReadWriteHeld(holder));

    ReadableCounter readable = new ReadableCounter(0);
    printf("value seen through interface: %d\n", writeReadWriteThroughInterface(readable));

    gShared = counter;
    printf("value seen through global: %d\n", writeReadWriteThroughGlobal(counter));

    addInLoop(counter, 4);
    printf("value after loop: %d\n", counter.value);
    return 0;
}
