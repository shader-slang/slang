//TEST:EXECUTABLE:

// Each call must use the current value's data and implementation together. The two
// implementations have identical storage, so a stale method gives the wrong sign even
// when the load reads the new magnitude. A copy made before the write keeps both.
interface IReading
{
    int read();
}

struct Positive : IReading
{
    int magnitude;
    int read() { return magnitude; }
}

struct Negative : IReading
{
    int magnitude;
    int read() { return -magnitude; }
}

[noinline]
IReading makeReading(int value)
{
    if (value < 0)
        return Negative(-value);
    return Positive(value);
}

[noinline]
void replace(out IReading reading, int value)
{
    reading = makeReading(value);
}

[noinline]
void flip(inout IReading reading)
{
    reading = makeReading(-reading.read());
}

void checkDirect()
{
    IReading reading = makeReading(3);
    let saved = reading;
    int before = reading.read();
    reading = makeReading(-5);
    printf("direct %d %d saved %d\n", before, reading.read(), saved.read());
}

void checkOut()
{
    IReading reading = makeReading(3);
    int before = reading.read();
    replace(reading, 5);
    int sameType = reading.read();
    replace(reading, -7);
    printf("out %d %d %d\n", before, sameType, reading.read());
}

void checkInOut()
{
    IReading reading = makeReading(-3);
    int before = reading.read();
    flip(reading);
    printf("inout %d %d\n", before, reading.read());
}

void checkAlias()
{
    IReading reading = makeReading(3);
    int before = reading.read();
    IReading* alias = __getAddress(reading);
    *alias = makeReading(-5);
    printf("alias %d %d\n", before, reading.read());
}

void checkLoop()
{
    IReading reading = makeReading(3);
    printf("loop %d", reading.read());
    // The same call site observes a different implementation on the second iteration.
    for (int i = 0; i < 2; ++i)
    {
        printf(" %d", reading.read());
        reading = makeReading(-5);
    }
    printf("\n");
}

export __extern_cpp int main()
{
    checkDirect();
    checkOut();
    checkInOut();
    checkAlias();
    checkLoop();
    return 0;
}
