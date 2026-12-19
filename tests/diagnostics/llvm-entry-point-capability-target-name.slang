//TEST:SIMPLE(diag=KERNEL, non-exhaustive):-target llvm-shader-ir -stage compute -entry computeMain
//TEST:SIMPLE(diag=HOST, non-exhaustive):-target llvm-ir -stage compute -entry computeMain

// The error for an entry point that uses what its target does not provide names the target.
// Each LLVM target has its own name there: `cpu_kernel_llvm` for the LLVM code of a kernel and
// `cpu_host_llvm` for host code that LLVM generates. The function below is for host C++ only,
// so an entry point of either LLVM target that uses it is rejected.
//
// The test checks the error and leaves out the notes that follow it.

[require(cpu_host_cpp)]
int hostCppOnly()
{
    return 1001;
}

[numthreads(1, 1, 1)]
void computeMain()
/*KERNEL:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage for 'cpu_kernel_llvm' compilation target.
*/
/*HOST:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage for 'cpu_host_llvm' compilation target.
*/
{
    hostCppOnly();
}
