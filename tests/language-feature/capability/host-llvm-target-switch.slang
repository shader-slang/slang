//TEST:SIMPLE(filecheck=HOST):-target llvm-host-ir -whole-program
//TEST:SIMPLE(filecheck=KERNEL):-target llvm-shader-ir -whole-program
//TEST:SIMPLE(filecheck=CPP):-target cpp -whole-program

// Host code that LLVM generates and the LLVM code of a kernel are the separate targets
// `cpu_host_llvm` and `cpu_kernel_llvm`, and the capability `llvm` covers both. A `case llvm:`
// arm therefore applies to host code as it does to a kernel, and a `case cpu_host_llvm:` arm
// takes precedence over it on a host target only.
// `tests/cpu-program/host-llvm-capability.slang` checks the same selection in an executable.

// HOST: ret i32 1002
// KERNEL: ret i32 1001
// CPP: return int(1000);
export int selectHostOrKernel()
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

// HOST: ret i32 2001
// KERNEL: ret i32 2001
// CPP: return int(2000);
export int selectLLVM()
{
    __target_switch
    {
    case llvm:
        return 2001;
    default:
        return 2000;
    }
}

// `cpp_llvm` covers four whole targets, so `case cpp_llvm:` is the same as one `case` for each
// of them. The `case cpu_kernel_llvm:` arm names one of those targets on its own and takes
// precedence on that target.
//
// HOST: ret i32 3001
// KERNEL: ret i32 3002
// CPP: return int(3001);
export int selectCppOrLLVM()
{
    __target_switch
    {
    case cpu_kernel_llvm:
        return 3002;
    case cpp_llvm:
        return 3001;
    default:
        return 3000;
    }
}
