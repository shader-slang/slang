//TEST:SIMPLE(filecheck=HOST):-target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=DEVICE):-target cpp -stage compute -entry computeMain

// A target that generates host C++ has the capability `cpu_host_cpp`, which is derived from
// `cpp`. A `case cpp:` arm therefore applies to host C++ as it does to the C++ of a shader
// kernel, and a `case cpu_host_cpp:` arm takes precedence over it on a host target only.
// `tests/cpu-program/host-cpp-capability.slang` checks the same selection in an executable.

int selectHostOrDevice()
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

RWStructuredBuffer<int> outputBuffer;

// HOST-NOT: 1001
// HOST: 1002
// HOST-NOT: 1001
// HOST: 2001
//
// DEVICE-NOT: 1002
// DEVICE: 1001
// DEVICE-NOT: 1002
// DEVICE: 2001
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectHostOrDevice();
    outputBuffer[1] = selectCpp();
}
