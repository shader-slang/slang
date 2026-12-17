//TEST:INTERPRET(filecheck=CHECK):
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry computeMain

// Checks `none` of an optional type whose value type is a struct with a field of an optional
// type. Lowering the outer `none` fills in a value of the struct, and that value holds a `none`
// of the field's type, which has to be lowered as well.

struct Inner
{
    Optional<int> limit = none;
    int count = 0;
}

struct Outer
{
    Optional<Inner> inner = none;
    int tag = 0;
}

Optional<Inner> findInner(int count)
{
    if (count < 0)
        return none;
    Inner inner = Inner();
    inner.count = count;
    if (count > 1)
        inner.limit = count * 10;
    return inner;
}

Optional<Outer> findOuter(int tag)
{
    if (tag < 0)
        return none;
    Outer outer = Outer();
    outer.tag = tag;
    outer.inner = findInner(tag - 1);
    return outer;
}

int describe(Optional<Outer> outer)
{
    // 0: no outer value; 1: no inner value; 2: no limit; otherwise the limit.
    if (let outerValue = outer)
    {
        if (let innerValue = outerValue.inner)
        {
            if (let limit = innerValue.limit)
                return limit;
            return 2;
        }
        return 1;
    }
    return 0;
}

RWStructuredBuffer<int> outputBuffer;

// HLSL-NOT: {{[Mm]akeOptionalNone}}
// HLSL: computeMain
[numthreads(1, 1, 1)]
void computeMain(uint3 threadId : SV_DispatchThreadID)
{
    outputBuffer[0] = describe(findOuter(int(threadId.x) - 1));
}

void main()
{
    // CHECK: 0 1 2 20 30
    printf("%d %d %d %d %d\n", describe(findOuter(-1)), describe(findOuter(0)),
        describe(findOuter(1)), describe(findOuter(3)), describe(findOuter(4)));
}
