//TEST:EXECUTABLE:

// The C++ backend emits every global variable before every function definition, so a function
// that the initializer of a global variable calls must be declared before the variable.

struct Point
{
    int x;
    int y;
}

[noinline]
Point makePoint(int x, int y)
{
    Point p;
    p.x = x;
    p.y = y;
    return p;
}

static Point gPoint = makePoint(3, 4);

// `new` calls the constructor of the class, which is a function as well.
class Counter
{
    int value;
    __init(int v) { value = v; }
}

static Counter gCounter = new Counter(5);

export __extern_cpp int main()
{
    gCounter.value += gPoint.x;
    printf("point: %d %d, counter: %d\n", gPoint.x, gPoint.y, gCounter.value);
    return 0;
}
