//TEST:EXECUTABLE(targets=llvm, filecheck=CHECK):

// A host executable that the LLVM backend builds is host code that LLVM generates, so its
// target is `cpu_host_llvm`. The capability `llvm` covers both `cpu_kernel_llvm` and
// `cpu_host_llvm`, so a switch that has only a `case llvm:` arm selects that arm, and a
// `case cpu_host_llvm:` arm takes precedence over the `case llvm:` arm.

int selectHostOrKernel()
{
    __target_switch
    {
    case cpu_host_llvm:
        return 1002;
    case llvm:
        return 1001;
    default:
        return 1000;
    }
}

// Returns 2001 for either LLVM target and 2000 for any other target. This test builds only with
// the LLVM backend, so the executable gets 2001.
int selectLLVM()
{
    __target_switch
    {
    case llvm:
        return 2001;
    default:
        return 2000;
    }
}

export __extern_cpp int main()
{
    // CHECK: 1002 2001
    printf("%d %d\n", selectHostOrKernel(), selectLLVM());
    return 0;
}
