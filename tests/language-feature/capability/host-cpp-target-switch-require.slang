//TEST:SIMPLE(filecheck=HOST):-target host-cpp -stage compute -entry computeMain

// A `case` of a `__target_switch` that names several targets is judged as a whole against
// the `[require(...)]` of its function. `selectHostOnly` is only compiled for host C++, so its
// `case cpp:` arm is valid although `cpp` also names `cpu_kernel_cpp`, and the body of the arm
// can use what only host C++ provides, such as a class.

class Box
{
    int value;
}

[require(cpu_host_cpp)]
int selectHostOnly()
{
    __target_switch
    {
    case cpp:
        {
            Box box = new Box();
            box.value = 4001;
            return box.value;
        }
    default:
        return 4000;
    }
}

RWStructuredBuffer<int> outputBuffer;

// HOST-NOT: 4000
// HOST: 4001
// HOST-NOT: 4000
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectHostOnly();
}
