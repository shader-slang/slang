//TEST:EXECUTABLE(targets=cpu):

// A host executable is generated from host C++, so its target is `cpu_host_cpp`. The
// capability `cpp` covers both `cpu_kernel_cpp` and `cpu_host_cpp`, so a switch that has only a
// `case cpp:` arm selects that arm, and a `case cpu_host_cpp:` arm takes precedence over the
// `case cpp:` arm.
//
// The test runs on `cpu` only, because the target of an executable that the LLVM back end builds
// is `cpu_host_llvm`. `host-llvm-capability.slang` is the same test for that target.

int selectHostOrKernel()
{
    __target_switch
    {
    case cpu_host_cpp:
        return 1002;
    case cpp:
        return 1001;
    default:
        return 1000;
    }
}

int selectCpp()
{
    __target_switch
    {
    case cpp:
        return 2001;
    default:
        return 2000;
    }
}

export __extern_cpp int main()
{
    printf("%d %d\n", selectHostOrKernel(), selectCpp());
    return 0;
}
