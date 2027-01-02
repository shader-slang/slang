//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program

// A module can call a function that it does not define. The link resolves such a function, so
// the LLVM module declares it with external linkage. LLVM rejects a declaration with any other
// linkage: its verifier reports the declaration, and the assembler stops the process when it
// writes object code for the module.
//
// The patterns below have `{{ }}` for a space, so that they do not match the text of this file,
// which the module holds when the compiler generates debug information.

// A function of another module.
extern int libraryValue(int x);

// A function without a body whose only definition is an intrinsic for another target.
__target_intrinsic(cpp, "(($0) + 1)")
int addOneInCpp(int x);

// CHECK-NOT: Global{{ }}is external
// CHECK-DAG: declare {{.*}}i32 @{{[A-Za-z0-9_]*}}libraryValue{{[A-Za-z0-9_]*}}(i32
// CHECK-DAG: declare {{.*}}i32 @{{[A-Za-z0-9_]*}}addOneInCpp{{[A-Za-z0-9_]*}}(i32
// CHECK-NOT: declare{{ }}private

export __extern_cpp int main()
{
    return libraryValue(1) + addOneInCpp(2);
}
