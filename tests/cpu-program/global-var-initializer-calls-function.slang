//TEST:EXECUTABLE(targets=cpu):

// The C++ backend emits every global variable before every function definition, so a function
// that the initializer of a global variable calls must be declared before the variable.
//
// The test runs on `cpu` only, because it checks the order of the declarations in the C++
// source, and a C++ prelude defines `externalTriple`. The initializers of global variables run
// on both back ends in `tests/llvm/executable-global-initializer.slang` and
// `tests/llvm/class-objects.slang`.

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

// A function without a body is defined outside the module, here by the prelude that `main`
// requires, so its declaration keeps external linkage instead of becoming `static` like the
// functions above. The declaration of an `__extern_cpp` function is `SLANG_PRELUDE_EXPORT`, and
// C++ rejects a declaration that is both `static` and `extern "C"`.
__extern_cpp int externalTriple(int value);

static int gTripled = externalTriple(2);

export __extern_cpp int main()
{
    __requirePrelude("SLANG_PRELUDE_EXPORT int externalTriple(int value) { return value * 3; }");
    gCounter.value += gPoint.x;
    printf(
        "point: %d %d, counter: %d, tripled: %d\n",
        gPoint.x,
        gPoint.y,
        gCounter.value,
        gTripled);
    return 0;
}
