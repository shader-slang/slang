//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// Each target of an `EXECUTABLE` test selects the backend that emits the executable: `cpu` is
// the C++ backend, and `llvm` is the LLVM backend. The test fails when a target silently falls
// back to the other backend.

// `main` returns 0, and the process ends with that value.
// CHECK: result code = 0

int isEmittedByLLVM()
{
    __target_switch
    {
    case llvm:
        return 1;
    case cpp:
        return 0;
    }
}

#if defined(TARGETS_LLVM)
static const int kExpectLLVM = 1;
#else
static const int kExpectLLVM = 0;
#endif

export __extern_cpp int main()
{
    // CHECK: backend ok
    if (isEmittedByLLVM() == kExpectLLVM)
        printf("backend ok\n");
    else
        printf("backend WRONG\n");
    return 0;
}
