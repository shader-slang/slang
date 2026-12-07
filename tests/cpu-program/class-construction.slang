//TEST:EXECUTABLE:

// Every construction of a class goes through a constructor, which allocates the object and runs
// the field initializers before the constructor's own body.

// A class without an explicit constructor gets a synthesized default constructor.
class Counter
{
    int value = 3;
    int step = 2;
}

// An explicit constructor runs the field initializers before its body.
class Configured
{
    int base = 7;
    int scale;

    __init(int s) { scale = s * base; }
}

export __extern_cpp int main()
{
    var counter = new Counter();
    counter.value += counter.step;
    printf("synthesized default constructor: %d %d\n", counter.value, counter.step);

    // Each `new` creates a separate object.
    let other = new Counter();
    printf("separate object: %d\n", other.value);

    let configured = new Configured(5);
    printf("explicit constructor: %d %d\n", configured.base, configured.scale);
    return 0;
}
