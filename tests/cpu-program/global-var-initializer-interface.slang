//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that the initializer of a global variable of a host program can use values of an
// interface type.
//
// The initializer of a global variable is code that no function calls, so a pass that starts
// from `main` and follows the calls never reaches it. The specialization of dynamic dispatch
// has to treat the initializers as starting points too. Otherwise the `IShape` and `IMaker`
// values below stay in the initializers in their unspecialized form, which the C++ emitter
// cannot emit.

interface IShape
{
    int area();
}

struct Square : IShape
{
    int side;
    int area() { return side * side; }
}

struct Rect : IShape
{
    int w;
    int h;
    int area() { return w * h; }
}

[noinline]
Square makeSquare(int side)
{
    Square s;
    s.side = side;
    return s;
}

[noinline]
Rect makeRect(int w, int h)
{
    Rect r;
    r.w = w;
    r.h = h;
    return r;
}

[noinline]
IShape pick(IShape shape)
{
    return shape;
}

[noinline]
IShape choose(int kind)
{
    if (kind == 0)
        return makeSquare(3);
    return makeRect(2, 5);
}

interface IHandle
{
    int handleOf();
}

struct File : IHandle
{
    int handle;
    int handleOf() { return handle; }
}

interface IMaker
{
    associatedtype Product : IHandle;
    Product make(int id);
}

struct FileMaker : IMaker
{
    typealias Product = File;
    File make(int id)
    {
        File f;
        f.handle = id;
        return f;
    }
}

[noinline]
IMaker getMaker()
{
    printf("getMaker\n");
    FileMaker m;
    return m;
}

// A value passes through a parameter and a result of the interface type.
static int gArea = pick(makeSquare(3)).area();

// The initializer has several blocks, because `&&` evaluates its right operand conditionally.
static bool gFlag = true;
static bool gBig = gFlag && pick(makeSquare(4)).area() > 5;

// `choose` returns one of two types, so the call of `area` is dispatched at run time.
static int gChosenArea = choose(1).area();

// The variable itself has the interface type, so the initializer converts the value that
// `choose` returns to the representation that a variable of type `IShape` stores.
static IShape gShape = choose(0);

// The type of the value that `make` returns is an associated type of the maker.
static int gHandle = getMaker().make(20).handleOf();

export __extern_cpp int main()
{
    printf("area %d\n", gArea);
    printf("big %d\n", int(gBig));
    printf("chosen %d\n", gChosenArea);
    printf("shape %d\n", gShape.area());
    printf("handle %d\n", gHandle);
    return 0;
}
