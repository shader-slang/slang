//TEST:SIMPLE(diag=KERNEL, non-exhaustive):-target llvm-shader-ir -stage compute -entry computeMain
//TEST:SIMPLE(diag=KERNEL, non-exhaustive):-target shader-object-code -emit-cpu-via-llvm -o llvm-entry-point-capability-target-name.obj -stage compute -entry computeMain
//TEST:SIMPLE(diag=KERNEL, non-exhaustive):-target callable -emit-cpu-via-llvm -stage compute -entry computeMain
//TEST:SIMPLE(diag=HOST, non-exhaustive):-target llvm-host-ir -stage compute -entry computeMain
//TEST:SIMPLE(diag=HOST, non-exhaustive):-target host-object-code -stage compute -entry computeMain
//TEST:SIMPLE(diag=HOST, non-exhaustive):-target sharedlib -emit-cpu-via-llvm -o llvm-entry-point-capability-target-name.dll -stage compute -entry computeMain
//TEST:SIMPLE(diag=HOST, non-exhaustive):-target host-host-callable -emit-cpu-via-llvm -stage compute -entry computeMain

// The error for an entry point that uses what its target does not provide names the target.
// Each LLVM target has its own name there: `cpu_kernel_llvm` for the LLVM code of a kernel and
// `cpu_host_llvm` for host code that LLVM generates. The function below is for host C++ only,
// so an entry point of either LLVM target that uses it is rejected.
//
// `TargetRequest::getTargetCaps` decides for each kind of output that the LLVM backend emits
// whether it is a kernel or host code, so the test has one line for each kind except an
// executable: `slang-test` runs the output of a `SIMPLE` line with `-target exe`, and
// `tests/cpu-program/cpu-host-capability.slang` checks the target of an executable.
// The lines for object code of a kernel and for a shared library name an output file, because
// `slangc` passes `-emit-cpu-via-llvm` on to a target that writes a file only when the command
// line has an output for the target. The compiler reports the error before it writes the file.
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
