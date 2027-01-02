//TEST:EXECUTABLE(filecheck=CHECK):

// A host executable is host code of one of the two backends: its target is `cpu_host_cpp` when
// the C++ backend builds it and `cpu_host_llvm` when the LLVM backend builds it. The capability
// `cpu_host` covers both targets, so a `case cpu_host:` arm applies to the executable of either
// backend, and an arm that names one of the two targets takes precedence over it.

int selectHost()
{
    __target_switch
    {
    case cpu_host:
        return 1001;
    default:
        return 1000;
    }
}

// Returns 2001 in the executable of the C++ backend and 2002 in the executable of the LLVM
// backend. An executable never gets 2000, because each of the two targets has an arm of its own.
int selectBackend()
{
    __target_switch
    {
    case cpu_host:
        return 2000;
    case cpu_host_cpp:
        return 2001;
    case cpu_host_llvm:
        return 2002;
    }
}

// A declaration names the capability to say that it is for host code of either backend.
[require(cpu_host)]
int hostOnly()
{
    return 3001;
}

#if defined(TARGETS_LLVM)
static const int kExpectedBackend = 2002;
#else
static const int kExpectedBackend = 2001;
#endif

export __extern_cpp int main()
{
    // `main` returns 0, and the process ends with that value.
    // CHECK: result code = 0
    // CHECK: host 1001
    printf("host %d\n", selectHost());

    // CHECK: backend ok
    if (selectBackend() == kExpectedBackend)
        printf("backend ok\n");
    else
        printf("backend WRONG\n");

    // CHECK: require 3001
    printf("require %d\n", hostOnly());
    return 0;
}
