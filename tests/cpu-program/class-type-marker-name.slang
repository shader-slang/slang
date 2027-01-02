//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// Checks that a declaration named `__ClassType` in a program is not taken for the interface of
// the core module that the compiler lets every class conform to. The class `C` below has such
// a declaration in its scope, and the program compiles and runs.

namespace N
{
    // A type of the program that has the name of the interface of the core module.
    struct __ClassType
    {
    }

    // A class whose scope has that type.
    class C
    {
        int x = 7;
    }
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    let c = new N.C();
    printf("x=%d\n", c.x);
    // CHECK-NEXT: x=7
    return 0;
    // CHECK-NEXT: }
}
