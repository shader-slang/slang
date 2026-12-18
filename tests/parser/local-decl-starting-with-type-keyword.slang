//TEST:INTERPRET(filecheck=CHECK):

// A statement that starts with a keyword for an expression that can be a type, such as
// `__first` or `__packBranch`, is a declaration when a name follows the type.

interface IStaticInt
{
    static int get();
}

struct IntConst<let N : int> : IStaticInt
{
    static int get() { return N; }
}

interface IHasElement
{
    associatedtype Element;
}

struct IntBox : IHasElement
{
    typealias Element = int;
}

struct FloatBox : IHasElement
{
    typealias Element = float;
}

// A type with a local variable whose type is the first type of a pack.
struct FirstHolder<each T>
    where nonempty(T)
{
    __first(T) value;

    __first(T) get()
    {
        __first(T) copy = value;
        return copy;
    }
}

// A type with a local variable whose type is a member of the first type of a pack.
struct ElementHolder<each T>
    where nonempty(T)
    where expand each T : IHasElement
{
    __first(T).Element value;

    __first(T).Element get()
    {
        __first(T).Element copy = value;
        return copy;
    }
}

// Return 1 for an empty pack and 2 for any other pack, through a local variable whose type
// depends on whether the pack is empty.
int choose<each T>()
{
    __packBranch(T, IntConst<1>, IntConst<2>) x;
    return x.get();
}

void main()
{
    FirstHolder<int, float> first = { 7 };
    //CHECK: first=7
    printf("first=%d\n", first.get());

    ElementHolder<IntBox, FloatBox> element = { 9 };
    //CHECK: element=9
    printf("element=%d\n", element.get());

    //CHECK: branch=1 2
    printf("branch=%d %d\n", choose<>(), choose<int>());
}
