//TEST:SIMPLE(filecheck=IR):-target hlsl -entry computeMain -stage compute -dump-ir-after lowerResultType

// The path that throws fills the value field of the result with a default value. Fields of the
// same type share one default value, so a struct that repeats a field type at every level of
// nesting takes a number of instructions that follows the number of levels.

enum MakeError
{
    Negative,
}

struct Leaf
{
    int count;
    float weight;
}

struct Pair
{
    Leaf first;
    Leaf second;
}

RWStructuredBuffer<int> outputBuffer;

// IR: func %makePair
// IR: [[LEAF:%[0-9]+]]{{.*}}= makeStruct(0 : Int, 0 : Float)
// IR-NEXT: = makeStruct([[LEAF]], [[LEAF]])
Pair makePair(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    Pair pair;
    pair.first.count = value;
    pair.first.weight = 1.0;
    pair.second.count = value + 1;
    pair.second.weight = 2.0;
    return pair;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    do
    {
        let pair = try makePair(int(dispatchThreadID.x) - 1);
        outputBuffer[0] = pair.first.count + pair.second.count;
    }
    catch (error : MakeError)
    {
        outputBuffer[0] = -1;
    }
}
