//TEST:EXECUTABLE(targets=cpu+llvm):

// A field access that crosses several class boundaries reads each intermediate reference from
// its object, and then accesses the field in the object that reference refers to. Consider
// `outer.inner.x = v`: it reads the `Inner` reference stored in the `Outer` object, and then
// writes `x` in the `Inner` object, which other references may share.

class Inner
{
    int x;

    __init(int v) { x = v; }
}

class Outer
{
    Inner inner;

    __init(Inner i) { inner = i; }
}

struct Holder
{
    Outer outer;
}

// The write goes to the shared `Inner` object, not to a copy held by `outer`.
[noinline]
void setNested(Outer outer, int v)
{
    outer.inner.x = v;
}

// The compound assignment reads the `Inner` reference once and updates the object it refers to.
[noinline]
void addNested(Outer outer, int v)
{
    outer.inner.x += v;
}

// A struct that holds a class reference reaches the same objects.
[noinline]
void setThroughHolder(Holder holder, int v)
{
    holder.outer.inner.x = v;
}

// After `outer.inner` is replaced, `outer.inner.x` refers to the new object, while a reference
// read earlier still refers to the old one.
[noinline]
int replaceThenWrite(Outer outer)
{
    Inner saved = outer.inner;
    outer.inner = new Inner(20);
    outer.inner.x = 30;
    return saved.x;
}

export __extern_cpp int main()
{
    Inner shared = new Inner(1);
    Outer first = new Outer(shared);
    Outer second = new Outer(shared);

    setNested(first, 7);
    printf("shared after write through first: %d\n", second.inner.x);

    addNested(second, 5);
    printf("shared after add through second: %d\n", first.inner.x);

    Holder holder = Holder(first);
    setThroughHolder(holder, 9);
    printf("shared after write through holder: %d\n", shared.x);

    printf("old inner after replace: %d\n", replaceThenWrite(first));
    printf("new inner of first: %d\n", first.inner.x);
    printf("inner of second: %d\n", second.inner.x);
    return 0;
}
