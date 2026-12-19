//TEST:SIMPLE(diag=CHECK, exit-code=0):-no-codegen

// Every class requires a host code target, `cpu_host`, which covers the two targets
// `cpu_host_cpp` and `cpu_host_llvm`. The requirement narrows what the members of a class
// require, and it is not a declaration that they support both targets: `Narrowed` has no
// `[require]` attribute, so its members can use a function that only one of the targets has,
// and the compiler reports nothing for them.
// `tests/diagnostics/class-declared-requirement-conflict.slang` has a class that declares
// `cpu_host` in an attribute, for which the same members are rejected.

[require(cpu_host_cpp)]
int onlyHostCpp()
{
    return 1;
}

class Narrowed
{
    int value;
    __init() { value = onlyHostCpp(); }
    int get() { return value + onlyHostCpp(); }
    static int make() { return onlyHostCpp(); }
}
