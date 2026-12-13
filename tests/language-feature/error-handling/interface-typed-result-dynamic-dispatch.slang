//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// The value and the error of a `throws` method of an interface differ from one implementation
// to another. A call through dynamic dispatch sees the union of them, so the result of each
// implementation is converted to that union on the way out.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// The two errors, and the two shapes, differ in size and in how they compute their result, so
// that a wrong tag or a wrong payload shows in the output.
interface IError
{
    int code();
}

struct SmallError : IError
{
    int value;
    int code() { return value; }
}

struct LargeError : IError
{
    float3 weights;
    int code() { return int(weights.x + weights.y + weights.z) + 100; }
}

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
    int width;
    int height;
    int area() { return width * height; }
}

// Each implementation of `IFactory` makes a shape of its own type and throws an error of its
// own type.
interface IFactory
{
    IShape make(int size) throws IError;

    // A method that returns nothing has a result without a value.
    void check(int size) throws IError;
}

// Makes a `Square`, or throws a `SmallError`.
struct SquareFactory : IFactory
{
    int limit;

    IShape make(int size) throws IError
    {
        if (size > limit)
            throw (IError)SmallError(size);
        return Square(size);
    }

    void check(int size) throws IError
    {
        if (size > limit)
            throw (IError)SmallError(size);
    }
}

// Makes a `Rect`, or throws a `LargeError`.
struct RectFactory : IFactory
{
    int height;

    IShape make(int size) throws IError
    {
        if (size < 0)
            throw (IError)LargeError(float3(-size, 0, 0));
        return Rect(size, height);
    }

    void check(int size) throws IError
    {
        if (size < 0)
            throw (IError)LargeError(float3(-size, 0, 0));
    }
}

// An implementation that never throws has no possible type for the error.
struct UnitFactory : IFactory
{
    IShape make(int size) throws IError { return Square(1); }

    void check(int size) throws IError {}
}

// The value of a method that returns an associated type has a different type in each
// implementation.
interface ISource
{
    associatedtype Shape : IShape;
    Shape get(int size) throws int;
}

struct SquareSource : ISource
{
    typealias Shape = Square;

    Square get(int size) throws int
    {
        if (size > 4)
            throw size;
        return Square(size);
    }
}

struct RectSource : ISource
{
    typealias Shape = Rect;

    Rect get(int size) throws int
    {
        if (size < 0)
            throw 100 - size;
        return Rect(size, 3);
    }
}

IFactory getFactory(int kind)
{
    if (kind == 0)
        return SquareFactory(4);
    if (kind == 1)
        return RectFactory(3);
    return UnitFactory();
}

ISource getSource(int kind)
{
    if (kind == 0)
        return SquareSource();
    return RectSource();
}

int areaOrError(int kind, int size)
{
    let factory = getFactory(kind);
    do
    {
        let shape = try factory.make(size);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int checkOrError(int kind, int size)
{
    let factory = getFactory(kind);
    do
    {
        try factory.check(size);
        return 1;
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int sourceAreaOrCode(int kind, int size)
{
    let source = getSource(kind);
    do
    {
        let shape = try source.get(size);
        return shape.area();
    }
    catch (code : int)
    {
        return -code;
    }
}

// A call on a value of a known implementation has one possible type for the value.
int squareSourceAreaOrCode(int size)
{
    ISource source = SquareSource();
    do
    {
        let shape = try source.get(size);
        return shape.area();
    }
    catch (code : int)
    {
        return -code;
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int base = int(dispatchThreadID.x);

    // CHECK: 9
    outputBuffer[0] = areaOrError(base, 3);
    // CHECK-NEXT: -5
    outputBuffer[1] = areaOrError(base, 5);
    // CHECK-NEXT: 6
    outputBuffer[2] = areaOrError(base + 1, 2);
    // CHECK-NEXT: -102
    outputBuffer[3] = areaOrError(base + 1, -2);
    // CHECK-NEXT: 1
    outputBuffer[4] = areaOrError(base + 2, 7);
    // CHECK-NEXT: 1
    outputBuffer[5] = areaOrError(base + 2, -7);

    // CHECK-NEXT: 1
    outputBuffer[6] = checkOrError(base, 3);
    // CHECK-NEXT: -5
    outputBuffer[7] = checkOrError(base, 5);
    // CHECK-NEXT: 1
    outputBuffer[8] = checkOrError(base + 1, 2);
    // CHECK-NEXT: -102
    outputBuffer[9] = checkOrError(base + 1, -2);
    // CHECK-NEXT: 1
    outputBuffer[10] = checkOrError(base + 2, 7);
    // CHECK-NEXT: 1
    outputBuffer[11] = checkOrError(base + 2, -7);

    // CHECK-NEXT: 9
    outputBuffer[12] = sourceAreaOrCode(base, 3);
    // CHECK-NEXT: -5
    outputBuffer[13] = sourceAreaOrCode(base, 5);
    // CHECK-NEXT: 6
    outputBuffer[14] = sourceAreaOrCode(base + 1, 2);
    // CHECK-NEXT: -102
    outputBuffer[15] = sourceAreaOrCode(base + 1, -2);

    // CHECK-NEXT: 4
    outputBuffer[16] = squareSourceAreaOrCode(base + 2);
    // CHECK-NEXT: -6
    outputBuffer[17] = squareSourceAreaOrCode(base + 6);
}
