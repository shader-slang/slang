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

// A class conforms to an interface that exists on one of the two targets: a type has to support
// every target of an interface that it conforms to, and it can support more targets. The second
// test line selects a language version that also compares each member of the interface with
// the function that implements it, for which the same rule holds.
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

// A `[require]` attribute does not change the rule: a class or a function that declares both
// targets conforms as well.
[require(cpu_host)]
class DeclaresBoth : IHostLlvm
{
    int get() { return 3; }
}

class FunctionDeclaresBoth : IHostLlvm
{
    [require(cpu_host)]
    int get() { return 3; }
}

// A function that uses the class without the interface is not limited to the target of the
// interface.
[require(cpu_host_llvm)]
int useClassOnHostLlvm()
{
    ConformsOnHostCpp object = new ConformsOnHostCpp(3);
    return object.get();
}

// Capability inference gives the requirement of a class to every declaration that uses the
// class. A function of a struct or of an extension that names a class in its signature, holds
// one in a field, or creates one therefore supports both targets, and it implements a member
// of an interface that exists on one of them.

class Plain
{
    int value;
}

[require(cpu_host_cpp)]
interface IUsesClass
{
    int read(Plain object);
    int create();
}

struct StructUsesClass : IUsesClass
{
    Plain held;
    int read(Plain object) { return object.value + held.value; }
    int create()
    {
        Plain created = new Plain();
        return created.value;
    }
}

struct Extended
{
    int base;
}

extension Extended : IUsesClass
{
    int read(Plain object) { return object.value + base; }
    int create()
    {
        Plain created = new Plain();
        return created.value + base;
    }
}

extension Plain : IUsesClass
{
    int read(Plain object) { return object.value + value; }
    int create()
    {
        Plain copy = this;
        return copy.value;
    }
}

// The same holds for a function that requires host code because it calls a function that
// declares `cpu_host`.

[require(cpu_host)]
int anyHost()
{
    return 5;
}

[require(cpu_host_cpp)]
interface IHostCppValue
{
    int get();
}

struct StructUsesHostFunction : IHostCppValue
{
    int get() { return anyHost(); }
}

// The targets that an implementation supports in addition can be any targets, such as the
// kernel target `cpu_kernel_cpp` that `cpp` covers besides `cpu_host_cpp`.

[require(cpp)]
int onlyCpp()
{
    return 2;
}

struct StructUsesKernelTarget : IHostCppValue
{
    int get() { return onlyCpp(); }
}
