//TEST:SIMPLE(filecheck=HOST_CPP):-target host-cpp -whole-program
//TEST:SIMPLE(filecheck=KERNEL_CPP):-target cpp -whole-program
//TEST:SIMPLE(filecheck=HOST_LLVM):-target llvm-host-ir -whole-program
//TEST:SIMPLE(filecheck=KERNEL_LLVM):-target llvm-shader-ir -whole-program
//TEST:SIMPLE(filecheck=HOST_CPP):-target host-cpp -whole-program -capability cpu_host
//TEST:SIMPLE(filecheck=HOST_LLVM):-target llvm-host-ir -whole-program -capability cpu_host
//TEST:SIMPLE(filecheck=HOST_LLVM):-target llvm-host-ir -whole-program -capability llvm
//TEST:SIMPLE(filecheck=KERNEL_LLVM):-target llvm-shader-ir -whole-program -capability llvm
//TEST:SIMPLE(filecheck=KERNEL_LLVM):-target llvm-shader-ir -whole-program -capability cpu_host

// The capability `cpu_host` covers the two targets of host code, `cpu_host_cpp` and
// `cpu_host_llvm`, so a `case cpu_host:` arm applies to host code of either backend and to no
// kernel.
// `tests/cpu-program/cpu-host-capability.slang` checks the same selection in an executable.
//
// The option `-capability` joins a capability to the capabilities of the target. `cpu_host` and
// `llvm` each cover two targets, and the join keeps the target of the compilation: the
// capability adds nothing to a target that it covers, and the compiler leaves it out for a
// target that it does not cover, as the last line shows for a kernel. The lines with
// `-capability` therefore select the same arms as the lines without it.

// HOST_CPP: return int(1001);
// KERNEL_CPP: return int(1000);
// HOST_LLVM: ret i32 1001
// KERNEL_LLVM: ret i32 1000
export int selectHost()
{
    __target_switch
    {
    case cpu_host:
        return 1001;
    default:
        return 1000;
    }
}

// An arm that names one target on its own takes precedence over `case cpu_host:` on that
// target, also when it comes later in the switch.
//
// HOST_CPP: return int(2001);
// KERNEL_CPP: return int(2000);
// HOST_LLVM: ret i32 2002
// KERNEL_LLVM: ret i32 2000
export int selectHostOrHostLLVM()
{
    __target_switch
    {
    case cpu_host:
        return 2001;
    case cpu_host_llvm:
        return 2002;
    default:
        return 2000;
    }
}

// `cpu_host` shares `cpu_host_cpp` with `cpp` and `cpu_host_llvm` with `llvm`. When two arms
// that each name several targets share a target, the arm that comes first applies to it.
//
// HOST_CPP: return int(3003);
// KERNEL_CPP: return int(3002);
// HOST_LLVM: ret i32 3003
// KERNEL_LLVM: ret i32 3001
export int selectHostBeforeBackend()
{
    __target_switch
    {
    case cpu_host:
        return 3003;
    case cpp:
        return 3002;
    case llvm:
        return 3001;
    default:
        return 3000;
    }
}

// HOST_CPP: return int(4002);
// KERNEL_CPP: return int(4002);
// HOST_LLVM: ret i32 4001
// KERNEL_LLVM: ret i32 4001
export int selectBackendBeforeHost()
{
    __target_switch
    {
    case cpp:
        return 4002;
    case llvm:
        return 4001;
    case cpu_host:
        return 4003;
    default:
        return 4000;
    }
}
