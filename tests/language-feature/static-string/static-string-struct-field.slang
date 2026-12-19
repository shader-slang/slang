//TEST:SIMPLE(filecheck=SHADER):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SHADER):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SHADER):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=KERNEL):-target cpp -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=KERNEL):-target cuda -entry computeMain -stage compute

// A `String` field of a struct in device code is a `StaticString`. The program below selects
// one of two structs when it runs and never uses the text, so the field stays in the struct
// that the target declares. HLSL, GLSL and Metal declare it as an `int`, as they declared a
// `String` field before the type existed, and kernel C++ and CUDA declare it as a pointer to
// constant bytes. SPIR-V and WGSL have no declaration for a field of either type, so the test
// has no line for them.

struct Named
{
    String name;
    int value;
}

RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Named items[2];
    items[0].value = 1;
    items[1].value = 2;
    outputBuffer[0] = items[tid.x & 1].value;
}

//SHADER: int name_0;
//KERNEL: const char* name_0;
