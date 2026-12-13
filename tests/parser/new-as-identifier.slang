//TEST:INTERPRET(filecheck=CHECK):

// `new` is a contextual keyword, so it remains usable as the name of a type, a label, a field and
// a method.

struct new
{
    int value;
}

struct Counter
{
    int new;
}

struct Factory
{
    static int new(int x) { return x + 1; }
}

int sumUntil(int limit)
{
    int sum = 0;
    // A label named `new`.
    new:
    for (int i = 1;; i++)
    {
        for (;;)
        {
            sum += i;
            if (sum >= limit)
                break new;
            break;
        }
    }
    return sum;
}

void main()
{
    // A declaration statement whose type is named `new`.
    new x;
    x.value = 3;
    new y = x;
    //CHECK: 6
    printf("%d\n", x.value + y.value);

    Counter counter;
    counter.new = 4;
    //CHECK: 4
    printf("%d\n", counter.new);

    //CHECK: 8
    printf("%d\n", Factory.new(7));

    //CHECK: 10
    printf("%d\n", sumUntil(8));
}
