//TEST:SIMPLE(diag=CHECK, non-exhaustive):-no-codegen
//TEST:SIMPLE(diag=MEMBER, non-exhaustive):-no-codegen -std 2026

// A class without a `[require]` attribute requires `cpu_host`, which limits the class to host
// code and does not declare the targets that it supports, so such a class conforms to an
// interface that exists on one target of host code
// (`tests/language-feature/capability/class-implied-requirement.slang`). The conformances here
// are the ones that stay rejected.
//
// The second test line selects a language version that also compares each member of an
// interface with the function that implements it, and the `MEMBER` annotations are its errors.
// The test checks the errors and leaves out the notes that follow each of them.

[require(cpu_host_cpp)]
int onlyHostCpp()
{
    return 1;
}

[require(cpu_host_cpp)]
interface IHostCpp
{
    int get();
}

// A class that names `cpu_host` in an attribute declares that it supports `cpu_host_llvm`,
// where the interface does not exist.
[require(cpu_host)]
class DeclaresBoth : IHostCpp
/*CHECK:
      ^^^^^^^^^^^^ dependencies not compatible on target
      ^^^^^^^^^^^^ 'DeclaresBoth' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
{
    int get() { return 3; }
/*MEMBER:
        ^^^ dependencies not compatible on target
        ^^^ 'get' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
}

// A function of a class can declare the two targets as well.
class FunctionDeclaresBoth : IHostCpp
{
    [require(cpu_host)]
    int get() { return 3; }
/*MEMBER:
        ^^^ dependencies not compatible on target
        ^^^ 'get' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
}

// A class exists on no target other than host code, so it lacks the target of this interface.
[require(hlsl)]
interface IGpu
{
    int get();
}

class OnGpu : IGpu
/*CHECK:
      ^^^^^ subtype missing target/stage support
      ^^^^^ subtype 'OnGpu' must have the same target/stage support as the supertype; 'OnGpu' is missing 'hlsl'
*/
{
    int get() { return 1; }
/*MEMBER:
        ^^^ requirement missing target/stage support
        ^^^ requirement 'get' must have the same target/stage support as the implementation; 'get' is missing 'hlsl'
*/
}

// This interface exists on both targets of host code, and the function that implements its
// member uses a function that only one of them has.
[require(cpu_host)]
interface IAnyHost
{
    int get();
}

class UsesOnlyHostCpp : IAnyHost
{
    int get() { return onlyHostCpp(); }
/*MEMBER:
        ^^^ requirement missing target/stage support
        ^^^ requirement 'get' must have the same target/stage support as the implementation; 'get' is missing 'cpu_host_llvm'
*/
}

// Only a requirement of host code is read as a limit and not as a declaration. A function that
// requires a target outside host code, here `cpu_kernel_cpp` through `cpp`, has to have the
// targets of the member that it implements, with or without an attribute.
[require(cpp)]
int onlyCpp()
{
    return 2;
}

struct UsesKernelTarget : IHostCpp
{
    int get() { return onlyCpp(); }
/*MEMBER:
        ^^^ dependencies not compatible on target
        ^^^ 'get' has dependencies that are not compatible on the required compilation target 'cpu_kernel_cpp'.
*/
}

// Code that uses a class through an interface requires the target of the interface.
class ConformsOnHostCpp : IHostCpp
{
    int get() { return 5; }
}

int getThroughInterface<T : IHostCpp>(T object)
{
    return object.get();
}

[require(cpu_host_llvm)]
int useThroughInterface()
/*CHECK:
    ^^^^^^^^^^^^^^^^^^^ dependencies not compatible on target
    ^^^^^^^^^^^^^^^^^^^ 'useThroughInterface' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
{
    ConformsOnHostCpp object = new ConformsOnHostCpp();
    return getThroughInterface(object);
}
