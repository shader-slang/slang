// Test a write to several components of a `bool` vector in a storage buffer.
//
// SPIR-V cannot have `bool` in a storage buffer, so such a vector is stored as an `int` vector. A
// write such as `buf[0].v2.yx = value` has to convert each component from `bool` to `int`, and has
// to keep the components that the swizzle does not name.

// TODO: Enable the llvm target. It also gives wrong values for a write to one component of a `bool`
// vector in a buffer, such as `buf[0].v3.x = value`.
//TEST:COMPARE_COMPUTE(targets=all-llvm, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute

// No pointer to `bool` may point into the storage buffer.
// SPIRV: OpEntryPoint
// SPIRV-NOT: OpTypePointer StorageBuffer %bool

// An element of the storage buffer, with a `bool` vector of each size.
struct Data
{
    bool2 v2;
    bool3 v3;
    bool4 v4;
};

//TEST_INPUT:set input = ubuffer(data=[1 0], stride=4)
RWStructuredBuffer<int> input;

//TEST_INPUT:set buf = ubuffer(stride=4, count=16)
RWStructuredBuffer<Data> buf;

//TEST_INPUT:set output = out ubuffer(stride=4, count=3)
RWStructuredBuffer<int> output;

int digits(bool4 v)
{
    return (v.x ? 1000 : 0) + (v.y ? 100 : 0) + (v.z ? 10 : 0) + (v.w ? 1 : 0);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    bool t = input[0] != 0;
    bool f = input[1] != 0;

    // Give every component a known value first.
    buf[0].v2 = bool2(t, f);
    buf[0].v3 = bool3(t, t, f);
    buf[0].v4 = bool4(t, t, f, f);

    // Every component, in another order.
    buf[0].v2.yx = bool2(t, f);
    // `v3.y` keeps its value.
    buf[0].v3.zx = bool2(t, f);
    // `v4.x` and `v4.z` keep their value.
    buf[0].v4.wy = bool2(t, f);

    // CHECK: {{^}}1{{$}}
    output[0] = digits(bool4(f, f, buf[0].v2));
    // CHECK-NEXT: {{^}}11{{$}}
    output[1] = digits(bool4(f, buf[0].v3));
    // CHECK-NEXT: {{^}}1001{{$}}
    output[2] = digits(buf[0].v4);
}
