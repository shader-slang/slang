//TEST:SIMPLE(diag=CHECK, non-exhaustive):-no-codegen
//TEST:SIMPLE(diag=MEMBER, non-exhaustive):-no-codegen -std 2026

// A type that conforms to an interface has to support every target of the interface, and it
// can support more targets. Every class requires `cpu_host`, which covers the two targets
// `cpu_host_cpp` and `cpu_host_llvm`, so a class conforms to an interface that exists on one of
// them (`tests/language-feature/capability/class-implied-requirement.slang`). The conformances
// here are the ones that are rejected.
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

// A class exists on no target other than host code, so it lacks the target of this interface.
[require(hlsl)]
interface IGpu
{
    int get();
}

class OnGpu : IGpu
/*CHECK:
      ^^^^^ subtype missing target/stage support
      ^^^^^ subtype 'OnGpu' must support every target/stage that the supertype supports; 'OnGpu' is missing 'hlsl'
*/
{
    int get() { return 1; }
/*MEMBER:
        ^^^ implementation missing target/stage support
        ^^^ implementation 'get' must support every target/stage that the interface requirement supports; 'get' is missing 'hlsl'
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
        ^^^ implementation missing target/stage support
        ^^^ implementation 'get' must support every target/stage that the interface requirement supports; 'get' is missing 'cpu_host_llvm'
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
