//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute

// A `throws` function whose value type or error type is an interface returns a `Result` that
// holds an existential. The functions below make the value, the error, or both of them need
// dynamic dispatch in the caller.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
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

// Both the value and the error have two possible types.
IShape makeShape(int kind) throws IError
{
    if (kind == 0)
        return Square(3);
    if (kind == 1)
        return Rect(2, 5);
    if (kind == 2)
        throw (IError)SmallError(7);
    throw (IError)LargeError(float3(1, 2, 3));
}

// Only the value has two possible types.
IShape makeShapeOrCode(int kind) throws int
{
    if (kind == 0)
        return Square(4);
    if (kind == 1)
        return Rect(3, 5);
    throw kind;
}

// Only the error has two possible types.
int halve(int value) throws IError
{
    if (value < 0)
        throw (IError)SmallError(-value);
    if (value % 2 != 0)
        throw (IError)LargeError(float3(value, 0, 0));
    return value / 2;
}

// The value and the error have one possible type each.
IShape makeSquare(int side) throws IError
{
    if (side <= 0)
        throw (IError)SmallError(side - 1);
    return Square(side);
}

// A function that never throws has no possible type for the error.
IShape makeRect(int width) throws IError
{
    return Rect(width, 2);
}

// A function that always throws has no possible type for the value.
IShape failToMakeShape(int code) throws IError
{
    throw (IError)SmallError(code);
}

// A `try` outside of a `do` passes the error of the callee on, and the function adds a type
// of its own to each side.
IShape makeShapeOrSquare(int kind) throws IError
{
    if (kind == 10)
        return Square(kind);
    if (kind == 11)
        throw (IError)LargeError(float3(kind, 0, 0));
    return try makeShape(kind);
}

// An optional value of an interface type has `none` as one more possible type.
Optional<IShape> findShape(int kind) throws IError
{
    IShape square = Square(6);
    if (kind == 0)
        return square;
    if (kind == 1)
        return none;
    throw (IError)SmallError(kind);
}

int areaOrError(int kind)
{
    do
    {
        let shape = try makeShape(kind);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int areaOrCode(int kind)
{
    do
    {
        let shape = try makeShapeOrCode(kind);
        return shape.area();
    }
    catch (code : int)
    {
        return -code;
    }
}

int halfOrError(int value)
{
    do
    {
        return try halve(value);
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int squareAreaOrError(int side)
{
    do
    {
        let shape = try makeSquare(side);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int rectAreaOrError(int width)
{
    do
    {
        let shape = try makeRect(width);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int failedAreaOrError(int code)
{
    do
    {
        let shape = try failToMakeShape(code);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int forwardedAreaOrError(int kind)
{
    do
    {
        let shape = try makeShapeOrSquare(kind);
        return shape.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int foundAreaOrError(int kind)
{
    do
    {
        let shape = try findShape(kind);
        if (let found = shape)
            return found.area();
        return 0;
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

// A `return` and a `throw` make the result in the type that the function returns, without a
// helper function that converts it.
// HLSL-NOT: upcastResult

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int base = int(dispatchThreadID.x);

    // CHECK: 9
    outputBuffer[0] = areaOrError(base);
    // CHECK-NEXT: 10
    outputBuffer[1] = areaOrError(base + 1);
    // CHECK-NEXT: -7
    outputBuffer[2] = areaOrError(base + 2);
    // CHECK-NEXT: -106
    outputBuffer[3] = areaOrError(base + 3);

    // CHECK-NEXT: 16
    outputBuffer[4] = areaOrCode(base);
    // CHECK-NEXT: 15
    outputBuffer[5] = areaOrCode(base + 1);
    // CHECK-NEXT: -2
    outputBuffer[6] = areaOrCode(base + 2);

    // CHECK-NEXT: 4
    outputBuffer[7] = halfOrError(base + 8);
    // CHECK-NEXT: -5
    outputBuffer[8] = halfOrError(base - 5);
    // CHECK-NEXT: -109
    outputBuffer[9] = halfOrError(base + 9);

    // CHECK-NEXT: 25
    outputBuffer[10] = squareAreaOrError(base + 5);
    // CHECK-NEXT: 3
    outputBuffer[11] = squareAreaOrError(base - 2);

    // CHECK-NEXT: 12
    outputBuffer[12] = rectAreaOrError(base + 6);

    // CHECK-NEXT: -8
    outputBuffer[13] = failedAreaOrError(base + 8);

    // CHECK-NEXT: 100
    outputBuffer[14] = forwardedAreaOrError(base + 10);
    // CHECK-NEXT: -111
    outputBuffer[15] = forwardedAreaOrError(base + 11);
    // CHECK-NEXT: 10
    outputBuffer[16] = forwardedAreaOrError(base + 1);
    // CHECK-NEXT: -7
    outputBuffer[17] = forwardedAreaOrError(base + 2);

    // CHECK-NEXT: 36
    outputBuffer[18] = foundAreaOrError(base);
    // CHECK-NEXT: 0
    outputBuffer[19] = foundAreaOrError(base + 1);
    // CHECK-NEXT: -2
    outputBuffer[20] = foundAreaOrError(base + 2);
}
