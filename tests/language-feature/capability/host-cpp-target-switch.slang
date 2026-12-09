//TEST:SIMPLE(filecheck=HOST):-target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=KERNEL):-target cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=CUDA):-target cuda -stage compute -entry computeMain

// Host C++ and the C++ of a shader kernel are the separate targets `cpu_host_cpp` and
// `cpu_kernel_cpp`, and the capability `cpp` covers both. A `case cpp:` arm therefore applies to
// host C++ as it does to the C++ of a shader kernel, and a `case cpu_host_cpp:` arm takes
// precedence over it on a host target only.
// `tests/cpu-program/host-cpp-capability.slang` checks the same selection in an executable.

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

// `cpp_cuda` covers three whole targets, so `case cpp_cuda:` is the same as one `case` for
// each of them. The `case cuda:` arm names one of those targets on its own and takes precedence
// on CUDA.
int selectCppOrCuda()
{
    __target_switch
    {
    case cuda:
        return 3002;
    case cpp_cuda:
        return 3001;
    default:
        return 3000;
    }
}

RWStructuredBuffer<int> outputBuffer;

// HOST-NOT: 1001
// HOST: 1002
// HOST-NOT: 1001
// HOST: 2001
//
// KERNEL-NOT: 1002
// KERNEL: 1001
// KERNEL-NOT: 1002
// KERNEL: 2001
// HOST: 3001
// KERNEL: 3001
//
// CUDA: 1000
// CUDA: 2000
// CUDA: 3002
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectHostOrKernel();
    outputBuffer[1] = selectCpp();
    outputBuffer[2] = selectCppOrCuda();
}
