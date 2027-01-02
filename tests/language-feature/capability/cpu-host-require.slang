//TEST:SIMPLE(diag=CHECK, exit-code=0):-no-codegen

// The capability `cpu_host` covers the two targets of host code, `cpu_host_cpp` and
// `cpu_host_llvm`. A function that requires one of those targets, or `cpu_host` itself, can
// use a function that requires `cpu_host`, and the compiler reports nothing for it.
// `tests/diagnostics/cpu-host-require-conflict.slang` has the uses that are rejected.

[require(cpu_host)]
int hostOnly()
{
    return 1;
}

[require(cpu_host_llvm)]
int fromHostLLVM()
{
    return hostOnly();
}

[require(cpu_host_cpp)]
int fromHostCpp()
{
    return hostOnly();
}

[require(cpu_host)]
int fromHost()
{
    return hostOnly();
}

// Two `[require(...)]` attributes name alternatives, so this function requires the same as
// `[require(cpu_host)]`.
[require(cpu_host_cpp)]
[require(cpu_host_llvm)]
int fromBothHostTargets()
{
    return hostOnly();
}
