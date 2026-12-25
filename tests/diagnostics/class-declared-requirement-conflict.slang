//TEST:SIMPLE(diag=CHECK, non-exhaustive):-no-codegen

// A class that names `cpu_host` in a `[require]` attribute declares that its members support
// the two targets of host code, `cpu_host_cpp` and `cpu_host_llvm`, so a member that uses a
// function that only one of the targets has is reported with the target it does not support.
// `tests/language-feature/capability/class-implied-requirement.slang` has the same members in
// a class without an attribute, which are accepted.
//
// The test checks the errors and leaves out the notes that follow each of them.

[require(cpu_host_cpp)]
int onlyHostCpp()
{
    return 1;
}

// A class that declares both targets of host code, with members that use a function of only
// one of them.
[require(cpu_host)]
class Declared
{
    int value;

    __init() { value = onlyHostCpp(); }
/*CHECK:
    ^^^^^^ dependencies not compatible on target
    ^^^^^^ 'Declared.init' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/

    int get() { return value + onlyHostCpp(); }
/*CHECK:
        ^^^ dependencies not compatible on target
        ^^^ 'get' has dependencies that are not compatible on the required compilation target 'cpu_host_llvm'.
*/
}
