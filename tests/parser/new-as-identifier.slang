//TEST:INTERPRET(filecheck=CHECK):

// `new` is a contextual keyword. It remains usable as the name of a label, a field and a
// method, and a statement that starts with `new` remains a declaration when `new` names a
// type, a generic type, a namespace or a variable.

// A type named `new` as the type of a local variable.
namespace plainType
{
    struct new
    {
        int value;
    }

    int test()
    {
        new x;
        x.value = 3;
        new y = x;
        return x.value + y.value;
    }
}

// A generic type named `new`, so the declaration starts with `new<int>`.
namespace genericType
{
    struct new<T>
    {
        T value;
    }

    int test()
    {
        new<int> x;
        x.value = 4;
        new<int> y = x;
        return x.value + y.value;
    }
}

// A namespace named `new` that qualifies the type of a local variable.
namespace namespaceName
{
    namespace new
    {
        struct Item
        {
            int value;
        }
    }

    int test()
    {
        new::Item x;
        x.value = 5;
        new.Item y = x;
        return x.value + y.value;
    }
}

// A parameter named `new` whose type supplies the type of a local variable.
namespace variableName
{
    interface IMaker
    {
        associatedtype Product;
    }

    struct Maker : IMaker
    {
        struct Product
        {
            int value;
        }
    }

    int test(Maker new)
    {
        new.Product x;
        x.value = 6;
        return x.value;
    }
}

// A type named `new` in the body of a lambda in a default argument. The parser reads such a
// body together with the declaration, before any name can be looked up.
namespace defaultArgument
{
    struct new
    {
        int value;
    }

    int test(int result = (() => {
        new x;
        x.value = 7;
        new y = x;
        return x.value + y.value;
    })())
    {
        return result;
    }
}

// A field named `new`.
struct Counter
{
    int new;
}

// A method named `new`.
struct Factory
{
    static int new(int x) { return x + 1; }
}

// Return the first of the sums 1, 1 + 2, 1 + 2 + 3, ... that reaches `limit`, leaving the
// nested loops through a label named `new`.
int sumUntil(int limit)
{
    int sum = 0;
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
    //CHECK: 6
    printf("%d\n", plainType.test());

    //CHECK: 8
    printf("%d\n", genericType.test());

    //CHECK: 10
    printf("%d\n", namespaceName.test());

    variableName.Maker maker;
    //CHECK: 6
    printf("%d\n", variableName.test(maker));

    //CHECK: 14
    printf("%d\n", defaultArgument.test());

    Counter counter;
    counter.new = 4;
    //CHECK: 4
    printf("%d\n", counter.new);

    //CHECK: 8
    printf("%d\n", Factory.new(7));

    //CHECK: 10
    printf("%d\n", sumUntil(8));
}
