// Checks that the initializer of a global variable can use values of an interface type.
//
// The initializer of a global variable is code that no function calls, so a pass that starts
// from the entry points and follows the calls never reaches it. The specialization of dynamic
// dispatch has to treat the initializers as starting points too. Otherwise the `IShape` values
// below stay in the initializers in their unspecialized form, which no target can emit.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CPP):-target cpp -entry computeMain -stage compute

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

Square makeSquare(int side)
{
    Square s;
    s.side = side;
    return s;
}

Rect makeRect(int w, int h)
{
    Rect r;
    r.w = w;
    r.h = h;
    return r;
}

IShape pick(IShape shape)
{
    return shape;
}

IShape choose(int kind)
{
    if (kind == 0)
        return makeSquare(3);
    return makeRect(2, 5);
}

int sum<each T : IInteger>(expand each T values)
{
    int result = 0;
    expand(result += int((each values).toInt()));
    return result;
}

// A value passes through a parameter and a result of the interface type.
static int gArea = pick(makeSquare(3)).area();

// The initializer has several blocks, because `&&` evaluates its right operand conditionally.
static bool gFlag = true;
static bool gBig = gFlag && pick(makeSquare(4)).area() > 5;

// `choose` returns one of two types, so the call of `area` is dispatched at run time.
static int gChosenArea = choose(1).area();

// The variable itself has the interface type. The initializer converts the value that
// `choose` returns, which the compiler represents as a tagged union of `Square` and `Rect`,
// to the representation that a variable of type `IShape` stores.
static IShape gShape = choose(0);

// The value of the initializer has a single possible type.
static IShape gRect = makeRect(4, 6);

// Each element of the array is converted in the same way.
static IShape gShapes[2] = { choose(1), choose(0) };

// A function assigns a whole array to a global variable, which needs the same conversion of
// each element as the initializer of `gShapes`.
static IShape gAssignedShapes[2];
void assignShapes()
{
    IShape shapes[2] = { choose(0), choose(1) };
    gAssignedShapes = shapes;
}

// `computeMain` calls `sum` with a different number of arguments, so the initializer is the
// only caller of this specialization of `sum`.
static int gSum = sum(1, 2, 3);

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// HLSL: computeMain
// SPIRV: OpEntryPoint
// CPP: computeMain
[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 9
    outputBuffer[0] = gArea;
    // CHECK-NEXT: 1
    outputBuffer[1] = int(gBig);
    // CHECK-NEXT: 10
    outputBuffer[2] = gChosenArea;
    // CHECK-NEXT: 9
    outputBuffer[3] = gShape.area();
    // CHECK-NEXT: 24
    outputBuffer[4] = gRect.area();
    // CHECK-NEXT: 10
    outputBuffer[5] = gShapes[0].area();
    // CHECK-NEXT: 9
    outputBuffer[6] = gShapes[1].area();

    assignShapes();
    // CHECK-NEXT: 9
    outputBuffer[7] = gAssignedShapes[0].area();
    // CHECK-NEXT: 10
    outputBuffer[8] = gAssignedShapes[1].area();

    // CHECK-NEXT: 6
    outputBuffer[9] = gSum;
    // CHECK-NEXT: 9
    outputBuffer[10] = sum(4, 5);
}
