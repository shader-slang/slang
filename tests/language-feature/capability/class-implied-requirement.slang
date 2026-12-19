//TEST:SIMPLE(diag=CHECK, exit-code=0):-no-codegen
//TEST:SIMPLE(diag=CHECK, exit-code=0):-no-codegen -std 2026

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

// For the same reason, a class without a `[require]` attribute conforms to an interface that
// exists on one of the two targets: the class and its functions do not declare the other
// target. The second test line selects a language version that also compares each member of
// the interface with the function that implements it.
// `tests/diagnostics/class-conformance-requirement.slang` has the conformances that are
// rejected.

[require(cpu_host_cpp)]
interface IHostCpp
{
    property int stored { get; set; }
    int get();
    static int make();
    __init(int v);
    __subscript(int i) -> int { get; }
}

class ConformsOnHostCpp : IHostCpp
{
    int value;
    property int stored
    {
        get { return value; }
        set { value = newValue; }
    }
    int get() { return value; }
    static int make() { return 7; }
    __init(int v) { value = v; }
    __subscript(int i) -> int { get { return value + i; } }
}

[require(cpu_host_llvm)]
interface IHostLlvm
{
    int get();
}

class ConformsOnHostLlvm : IHostLlvm
{
    int get() { return 4; }
}

// A function that uses the class without the interface is not limited to the target of the
// interface.
[require(cpu_host_llvm)]
int useClassOnHostLlvm()
{
    ConformsOnHostCpp object = new ConformsOnHostCpp(3);
    return object.get();
}
