//TEST:SIMPLE(diag=CAPABILITY):-target spirv -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target glsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target metal -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target wgsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target cuda -stage compute -entry computeMain
//TEST:SIMPLE(diag=CAPABILITY):-target cpp -stage compute -entry computeMain

// A value of a class-only interface type is a reference to an instance of a class, which only
// host C++ code can represent, so every class-only interface requires the capability
// `cpu_host_cpp`, as every class does. Capability checking rejects an entry point for another
// target that uses the interface and points at the use. The program below declares no class,
// so the interface itself is what the check reports.

interface IShape : IClass
/*CAPABILITY:
          ^^^^^^ see definition of 'IShape'
          ^^^^^^ 'IShape' is a class-only interface; a value of its type is a reference to an instance of a class, and classes are supported only on the host C++ target (cpu_host_cpp), not on GPU targets
*/
{
    float area();
}

float areaOf(Optional<IShape> shape)
{
    if (let s = shape)
        return s.area();
    return 0.0f;
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CAPABILITY:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    Optional<IShape> shape = none;
/*CAPABILITY:
    ^^^^^^^^ see using of 'IShape'
*/
    outputBuffer[0] = areaOf(shape);
}
