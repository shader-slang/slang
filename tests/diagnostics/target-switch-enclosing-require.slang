//TEST:SIMPLE(diag=CHECK):-target host-cpp

// A member function declares the requirement of the type that encloses it, and a `case` of a
// `__target_switch` is judged against that requirement.

[require(cpu_host_cpp)]
int onlyHost()
{
    return 1;
}

// Every class requires `cpu_host_cpp`, so a member function of a class cannot reach HLSL, and
// the arm is reported as it is in a function that has `[require(cpu_host_cpp)]` itself.
class Chooser
{
    int unreachableCase()
//CHECK:^^^^^^^^^^^^^^^ see definition of 'unreachableCase'
    {
        __target_switch
        {
        case hlsl:
//CHECK:     ^^^^ conflicting capability requirement
//CHECK:     ^^^^ + hlsl}' that is conflicting with the 'enclosing function's current capability requirement
            return 1;
        case cpp:
            return onlyHost();
        }
    }
}

// A function that declares no requirement can be compiled for both targets that `cpp` names, so
// the body of its `case cpp:` arm has to be valid for `cpu_kernel_cpp` as well.
int noRequirement()
/*CHECK:
    ^^^^^^^^^^^^^ see definition of 'noRequirement'
*/
{
    __target_switch
    {
    case cpp:
        return onlyHost();
//CHECK:^^^^^^ conflicting capability requirement
//CHECK:^^^^^^ + cpu_host_cpp}' that is conflicting with the 'target_switch's current capability requirement
    default:
        return 0;
    }
}
