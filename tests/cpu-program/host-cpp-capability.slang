//TEST:EXECUTABLE:

// A host executable is generated from host C++, so its target has the capability
// `cpu_host_cpp`. The `case cpu_host_cpp:` arm is selected over the `case cpp:` arm, and a
// switch that has only a `case cpp:` arm selects that arm, because `cpu_host_cpp` is derived
// from `cpp`.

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

export __extern_cpp int main()
{
    printf("%d %d\n", selectHostOrDevice(), selectCpp());
    return 0;
}
