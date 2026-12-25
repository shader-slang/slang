//TEST:SIMPLE(filecheck=HOST):-target llvm-host-ir -whole-program -O0

// The test compiles with `-O0`, because the patterns look for the calls of `hostLLVMValue`, and
// LLVM replaces such a call by the value that the function returns when it optimizes.
//
// A `case` of a `__target_switch` that names several targets is valid in a function with a
// `[require(...)]` when the case and the requirement have a target and a stage in common; the
// targets of the case that the requirement cannot reach are skipped. The two functions below
// are only compiled for host code that LLVM generates, so a `case llvm:` arm and a
// `case cpu_host:` arm are valid although `llvm` also names `cpu_kernel_llvm` and `cpu_host`
// also names `cpu_host_cpp`, and the body of such an arm can use what only `cpu_host_llvm`
// provides.

[require(cpu_host_llvm)]
int hostLLVMValue()
{
    return 4001;
}

// HOST-LABEL: define i32 @{{.*}}selectByLLVM
// HOST: call i32 @{{.*}}hostLLVMValue
[require(cpu_host_llvm)]
export int selectByLLVM()
{
    __target_switch
    {
    case llvm:
        return hostLLVMValue();
    default:
        return 4000;
    }
}

// HOST-LABEL: define i32 @{{.*}}selectByCpuHost
// HOST: call i32 @{{.*}}hostLLVMValue
[require(cpu_host_llvm)]
export int selectByCpuHost()
{
    __target_switch
    {
    case cpu_host:
        return hostLLVMValue();
    default:
        return 5000;
    }
}
