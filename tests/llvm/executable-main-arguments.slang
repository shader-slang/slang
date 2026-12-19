//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// An executable passes the arguments of its command line to `main`, and the result of `main` is
// the exit code of the process. On Windows, an executable that the LLVM backend builds has no
// startup code of the C runtime library, so the entry point that the backend emits gets the
// arguments from `slang-rt` and ends the process with the result of `main`.

// `slang-test` runs the executable without arguments, so `argc` is 1 and the result is 7.
// CHECK: result code = 7

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    // CHECK: argc 1
    printf("argc %d\n", argc);

    // The first argument is the path of the executable, which has the name of this test.
    // CHECK: program {{.*}}executable-main-arguments
    printf("program %s\n", argv[0]);
    return argc + 6;
}
