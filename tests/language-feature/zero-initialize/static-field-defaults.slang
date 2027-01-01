//TEST:COMPARE_COMPUTE(targets=cpu+vk+dx12, filecheck-buffer=CHECK): -output-using-type -xslang -zero-initialize

// Each field initializer must run once per instance. Sharing a single Leaf value
// would give both fields the same ID.
static uint counter;
uint nextID()
{
    return ++counter;
}

struct Leaf
{
    uint id = nextID();
    uint mask = 23;
};

struct Pair
{
    Leaf first;
    Leaf second;
};

// A user-defined constructor also takes precedence over implicit zero initialization.
struct Constructed
{
    uint value;

    __init()
    {
        value = 41;
    }
};

static Pair pair;
static Constructed constructed;

//TEST_INPUT:ubuffer(data=[99 99 99 99], stride=4):out,name=result
RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void computeMain()
{
    result[0] = counter;
    result[1] = uint(pair.first.id != pair.second.id);
    result[2] = pair.second.mask;
    result[3] = constructed.value;
}

// CHECK: type: uint32_t
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}23{{$}}
// CHECK-NEXT: {{^}}41{{$}}
