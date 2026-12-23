//TEST:SIMPLE(filecheck=IR): -no-codegen -dump-ir -g0 -validate-ir

#language 2025

static uint counter = 0;

uint nextID()
{
    return ++counter;
}

struct Leaf
{
    uint id = nextID();
};

struct Pair
{
    Leaf first;
    Leaf second;
};

// In Slang 2025, the cast from zero lowers through an empty initializer list.
// Each Leaf needs its own call to nextID(), so we cannot reuse the first Leaf
// when we build the second one.
static Pair pair = (Pair)0;

// IR: global_var %pair
// IR: [[A:%[0-9]+]]{{.*}}= call %nextID()
// IR-NEXT: [[FIRST:%[0-9]+]]{{.*}}= makeStruct([[A]])
// IR-NEXT: [[B:%[0-9]+]]{{.*}}= call %nextID()
// IR-NEXT: [[SECOND:%[0-9]+]]{{.*}}= makeStruct([[B]])
// IR-NEXT: = makeStruct([[FIRST]], [[SECOND]])

RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void main()
{
    result[0] = pair.first.id;
    result[1] = pair.second.id;
}
