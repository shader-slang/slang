// Test a write to several components of a matrix row in a storage buffer.
//
// Many targets store such a matrix as an array of vectors. The write to a row then has to become a
// write to each component, at a place that depends on the matrix layout. This used to stop the
// compiler with an internal error.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -xslang -matrix-layout-row-major
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -xslang -matrix-layout-column-major

//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL):-target wgsl -entry computeMain -stage compute

// SPIRV: OpEntryPoint
// METAL: computeMain
// WGSL: fn computeMain

// An element of the storage buffer, with an `int` and a `float` matrix, because targets store them
// in different ways.
struct Data
{
    int2x3 intMatrix;
    float2x3 floatMatrix;
};

//TEST_INPUT:set input = ubuffer(data=[1], stride=4)
RWStructuredBuffer<int> input;

//TEST_INPUT:set buf = ubuffer(stride=4, count=64)
RWStructuredBuffer<Data> buf;

//TEST_INPUT:set output = out ubuffer(stride=4, count=4)
RWStructuredBuffer<int> output;

int digits(int3 v)
{
    return v.x * 100 + v.y * 10 + v.z;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int row = input[0];

    // Give every component a known value first.
    buf[0].intMatrix[0] = int3(1, 2, 3);
    buf[0].intMatrix[1] = int3(4, 5, 6);
    buf[0].floatMatrix[0] = float3(1, 2, 3);
    buf[0].floatMatrix[1] = float3(4, 5, 6);

    // The middle component of the row keeps its value.
    buf[0].intMatrix[row].zx = int2(7, 8);
    buf[0].floatMatrix[row].zx = float2(7, 8);
    // CHECK: {{^}}857{{$}}
    output[0] = digits(buf[0].intMatrix[1]);
    // CHECK-NEXT: {{^}}857{{$}}
    output[1] = digits(int3(buf[0].floatMatrix[1]));

    // A matrix swizzle writes to several rows.
    buf[0].intMatrix._m01_m00_m11 = int3(9, 0, 1);
    buf[0].floatMatrix._m01_m00_m11 = float3(9, 0, 1);

    // CHECK-NEXT: {{^}}93817{{$}}
    output[2] = digits(buf[0].intMatrix[0]) * 1000 + digits(buf[0].intMatrix[1]);
    // CHECK-NEXT: {{^}}93817{{$}}
    output[3] = digits(int3(buf[0].floatMatrix[0])) * 1000 + digits(int3(buf[0].floatMatrix[1]));
}
