// Test a write to several components of a row of a `bool` matrix in a storage buffer.
//
// The write has to become a write to each component, at a place that depends on the matrix layout.
// For SPIR-V, it also has to convert each component from `bool` to `int`.

// TODO: Enable the llvm target. It also gives wrong values for a write to one component of a `bool`
// matrix in a buffer, such as `buf[0].m[1].x = value`.
//TEST:COMPARE_COMPUTE(targets=all-llvm, filecheck-buffer=CHECK):-output-using-type -xslang -matrix-layout-row-major
//TEST:COMPARE_COMPUTE(targets=all-llvm, filecheck-buffer=CHECK):-output-using-type -xslang -matrix-layout-column-major
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute

// No pointer to `bool` may point into the storage buffer.
// SPIRV: OpEntryPoint
// SPIRV-NOT: OpTypePointer StorageBuffer %bool

// An element of the storage buffer. The matrix is not square, so that a mix-up of rows and columns
// changes the result.
struct Data
{
    bool2x3 m;
};

//TEST_INPUT:set input = ubuffer(data=[1 0], stride=4)
RWStructuredBuffer<int> input;

//TEST_INPUT:set buf = ubuffer(stride=4, count=16)
RWStructuredBuffer<Data> buf;

//TEST_INPUT:set output = out ubuffer(stride=4, count=3)
RWStructuredBuffer<int> output;

int digits(bool3 v)
{
    return (v.x ? 100 : 0) + (v.y ? 10 : 0) + (v.z ? 1 : 0);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    bool t = input[0] != 0;
    bool f = input[1] != 0;
    int row = input[0];

    // Give every component a known value first.
    buf[0].m[0] = bool3(t, f, t);
    buf[0].m[1] = bool3(t, t, f);

    // The middle component of the row keeps its value.
    buf[0].m[row].zx = bool2(t, f);
    // CHECK: {{^}}11{{$}}
    output[0] = digits(buf[0].m[1]);

    // A matrix swizzle writes to several rows.
    buf[0].m._m01_m00_m11 = bool3(t, f, f);

    // CHECK-NEXT: {{^}}11{{$}}
    output[1] = digits(buf[0].m[0]);
    // CHECK-NEXT: {{^}}1{{$}}
    output[2] = digits(buf[0].m[1]);
}
