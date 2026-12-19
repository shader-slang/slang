//TEST:EXECUTABLE(targets=cpu+llvm):

// A class can have a field of an interface type. The address of the field is taken through the
// class reference, `get_field_addr(obj, key)`, and the class reference is not a pointer. The pass
// that specializes dynamic dispatch treats such a field like a field of a struct: it collects the
// types of the values that the program stores into the field, and a read of the field sees only
// those types.
// `tests/diagnostics/class-interface-field-dynamic-dispatch.slang` covers the rejected form.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

interface IShape
{
    int area();
}

// `Circle` and `Rect` are structs, so a field of type `IShape` holds a copy of the value.
struct Circle : IShape
{
    int r;
    int area() { return r * r * 3; }
}

struct Rect : IShape
{
    int w;
    int h;
    int area() { return w * h; }
}

// `Square` is a class, so a field of type `IShape` holds a reference to an instance of it.
class Square : IShape
{
    int side;

    __init(int s) { side = s; }

    int area() { return side * side; }
}

// Two types are stored into `shape`, so a call through it is dispatched on the type of the value
// that the object holds. A `Square` is never stored into this field, so it is not one of the
// cases, although it implements `IShape`.
class Holder
{
    IShape shape;

    __init(int s)
    {
        if (s > 0)
        {
            Rect r;
            r.w = s;
            r.h = 2;
            shape = r;
        }
        else
        {
            Circle c;
            c.r = 2;
            shape = c;
        }
    }
}

// A store through a parameter is a store into the object of the caller.
[noinline]
void setCircle(Holder holder, int r)
{
    Circle c;
    c.r = r;
    holder.shape = c;
}

[noinline]
int areaOf(Holder holder)
{
    return holder.shape.area();
}

// Only instances of one class are stored into `shape`, so a call through it needs no dispatch,
// and the field holds a reference that keeps the instance alive.
class SquareHolder
{
    IShape shape;

    __init(int s) { shape = new Square(s); }
}

// Returns the area of the square times ten, plus the number of objects that are alive because
// of the holder, which is two: the holder and the square.
[noinline]
int areaOfSquare(int s)
{
    int before = int(liveObjectCount());
    let holder = new SquareHolder(s);
    int created = int(liveObjectCount()) - before;
    return holder.shape.area() * 10 + created;
}

// The elements of an array field are addressed through the address of the field.
class Gallery
{
    IShape shapes[2];

    __init(int s)
    {
        Rect r;
        r.w = s;
        r.h = 5;
        shapes[0] = r;
        Circle c;
        c.r = s;
        shapes[1] = c;
    }
}

[noinline]
int totalArea(Gallery gallery)
{
    int total = 0;
    for (int i = 0; i < 2; i++)
        total += gallery.shapes[i].area();
    return total;
}

// Returns a `Rect` for a positive `s` and a `Circle` otherwise.
[noinline]
IShape makeShape(int s)
{
    if (s > 0)
    {
        Rect r;
        r.w = s;
        r.h = 3;
        return r;
    }
    Circle c;
    c.r = 2;
    return c;
}

// The deinitializer of a class runs when the last reference to an instance is released, and no
// call in the program names it. The calls through interface values in it are specialized like
// the calls in any other function: the ones through the fields of the object see the types that
// the program stores into the fields, and the one through a local value is dispatched on it.
class Announcer
{
    int size;
    IShape shape;
    IShape square;

    __init(int s)
    {
        size = s;
        shape = makeShape(s);
        square = new Square(s + 1);
    }

    __deinit
    {
        printf("deinit: %d %d %d\n", shape.area(), square.area(), makeShape(size - 1).area());
    }
}

// Creates an `Announcer` and drops the only reference to it, which runs the deinitializer.
[noinline]
void announce(int s)
{
    let announcer = new Announcer(s);
    printf("before deinit: %d\n", announcer.shape.area());
}

[noinline]
void run()
{
    let rect = new Holder(3);
    let circle = new Holder(0);
    printf("rect: %d\n", areaOf(rect));
    printf("circle: %d\n", areaOf(circle));

    setCircle(rect, 1);
    printf("after store through parameter: %d\n", areaOf(rect));

    printf("square: %d\n", areaOfSquare(4));

    let gallery = new Gallery(2);
    printf("gallery: %d\n", totalArea(gallery));

    announce(2);
    announce(0);
}

export __extern_cpp int main()
{
    run();
    printf("live objects at the end: %d\n", int(liveObjectCount()));
    return 0;
}
