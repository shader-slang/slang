//TEST:SIMPLE(diag=CHECK):-target spirv -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target glsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target metal -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target wgsl -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target cuda -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target cpp -stage compute -entry computeMain
//TEST:SIMPLE(diag=CHECK):-target llvm-shader-ir -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=HOST):-target host-cpp -stage compute -entry computeMain

// A function that requires the capability `cpu_host` is for host code of either backend: host
// C++ (`cpu_host_cpp`) and host code that LLVM generates (`cpu_host_llvm`). Capability checking
// rejects an entry point of any other target that uses the function. The C++ and the LLVM code
// of a kernel are such targets (`cpu_kernel_cpp` and `cpu_kernel_llvm`), like the targets of a
// GPU. An entry point of host C++ is accepted.

// HOST: return int(1001);
[require(cpu_host)]
/*CHECK:
 ^^^^^^^ see declaration of 'require'
*/
int hostOnly()
/*CHECK:
    ^^^^^^^^ see definition of 'hostOnly'
*/
{
    return 1001;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CHECK:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    outputBuffer[0] = hostOnly();
/*CHECK:
                      ^^^^^^^^ see using of 'hostOnly'
*/
}
