//TEST:SIMPLE(diag=CHECK, non-exhaustive):-no-codegen

// The capability `cpu_host` covers the two targets of host code, `cpu_host_cpp` and
// `cpu_host_llvm`. A function whose `[require(...)]` names a target outside `cpu_host`, or
// that requires `cpu_host` and uses what only one of the two targets provides, is reported
// with the target on which its dependencies are not available.
// `tests/language-feature/capability/cpu-host-require.slang` has the uses that are accepted.
//
// The test checks the errors and leaves out the notes that follow each of them.

[require(cpu_host)]
int hostOnly()
{
    return 1;
}

[require(cpu_host_cpp)]
int hostCppOnly()
{
    return 2;
}

// `cpu_host` includes `cpu_host_llvm`, which `hostCppOnly` does not support.
[require(cpu_host)]
int fromHostToHostCpp()
/*CHECK:
    ^^^^^^^^^^^^^^^^^ dependencies not compatible on target
    ^^^^^^^^^^^^^^^^^ 'fromHostToHostCpp' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
{
    return hostCppOnly();
}

// `llvm` includes `cpu_kernel_llvm`, which `cpu_host` does not.
[require(llvm)]
int fromLLVM()
/*CHECK:
    ^^^^^^^^ dependencies not compatible on target
    ^^^^^^^^ 'fromLLVM' has dependencies that are not compatible on the required compilation target 'cpu_kernel_llvm'.
*/
{
    return hostOnly();
}

// `cpp` includes `cpu_kernel_cpp`, which `cpu_host` does not.
[require(cpp)]
int fromCpp()
/*CHECK:
    ^^^^^^^ dependencies not compatible on target
    ^^^^^^^ 'fromCpp' has dependencies that are not compatible on the required compilation target 'cpu_kernel_cpp'.
*/
{
    return hostOnly();
}
