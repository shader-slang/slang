//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -xslang -std -xslang legacy

// A generic function that throws is called with a value of interface type, so the function is
// specialized for the set of types that the value can hold. The generic parameter appears in the
// value of the result of `checked` and in the error of the result of `areaWithin`.
//
// Only the legacy language accepts these calls. They specialize a generic with an existential
// type, which Slang 2025 and later reject with E33180, so the test selects the legacy language.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// There is one error type and there are two shapes. The shapes differ in size and in how they
// compute their area, so that a wrong tag or a wrong payload shows in the output.
interface IError
{
    int code();
}

struct SmallError : IError
{
    int value;
    int code() { return value; }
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

T checked<T : IShape>(T shape, int limit) throws IError
{
    if (shape.area() > limit)
        throw (IError)SmallError(shape.area());
    return shape;
}

int areaWithin<T : IShape>(T shape, int limit) throws T
{
    if (shape.area() > limit)
        throw shape;
    return shape.area();
}

IShape getShape(int kind)
{
    if (kind == 0)
        return Square(3);
    return Rect(2, 5);
}

int areaOrError(int kind, int limit)
{
    let shape = getShape(kind);
    do
    {
        let result = try checked(shape, limit);
        return result.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int squareAreaOrError(int limit)
{
    IShape shape = Square(4);
    do
    {
        let result = try checked(shape, limit);
        return result.area();
    }
    catch (error : IError)
    {
        return -error.code();
    }
}

int areaOrMinusOne(int kind, int limit)
{
    let shape = getShape(kind);
    do
    {
        return try areaWithin(shape, limit);
    }
    catch
    {
        return -1;
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int base = int(dispatchThreadID.x);

    // `areaOrError` reports an error as the negated area, so each check matches a whole line:
    // `9` alone would also match `-9`.

    // CHECK: {{^}}9{{$}}
    outputBuffer[0] = areaOrError(base, 9);
    // CHECK-NEXT: {{^}}-9{{$}}
    outputBuffer[1] = areaOrError(base, 8);
    // CHECK-NEXT: {{^}}10{{$}}
    outputBuffer[2] = areaOrError(base + 1, 10);
    // CHECK-NEXT: {{^}}-10{{$}}
    outputBuffer[3] = areaOrError(base + 1, 9);
    // CHECK-NEXT: {{^}}16{{$}}
    outputBuffer[4] = squareAreaOrError(base + 20);
    // CHECK-NEXT: {{^}}-16{{$}}
    outputBuffer[5] = squareAreaOrError(base + 2);
    // CHECK-NEXT: {{^}}9{{$}}
    outputBuffer[6] = areaOrMinusOne(base, 9);
    // CHECK-NEXT: {{^}}-1{{$}}
    outputBuffer[7] = areaOrMinusOne(base + 1, 9);
    // CHECK-NEXT: {{^}}10{{$}}
    outputBuffer[8] = areaOrMinusOne(base + 1, 10);
}
