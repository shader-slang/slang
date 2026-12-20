//TEST:SIMPLE(filecheck=HOST):-target host-cpp -stage compute -entry computeMain

// A function declares the requirement of the declarations that enclose it, and a `case` of a
// `__target_switch` is judged against that requirement as it is against a `[require(...)]` on
// the function itself. Every class requires `cpu_host_cpp`, so the `case cpp:` arm of a member
// of a class is only checked for host C++ and can call `onlyHost`. The same holds for a member
// of a type that has a `[require(cpu_host_cpp)]` attribute, and for a `__target_switch` that is
// nested in an arm of another one.

[require(cpu_host_cpp)]
int onlyHost(int value)
{
    return value;
}

// `Chooser` has no `[require]` attribute, so its members get `cpu_host_cpp` only from the
// requirement that every class has.
class Chooser
{
    int value;

    __init()
    {
        __target_switch
        {
        case cpp:
            value = onlyHost(5011);
        default:
            value = 5010;
        }
    }

    int choose()
    {
        __target_switch
        {
        case cpp:
            return onlyHost(5021);
        default:
            return 5020;
        }
    }

    static int chooseStatic()
    {
        __target_switch
        {
        case cpp:
            return onlyHost(5031);
        default:
            return 5030;
        }
    }

    property int choice
    {
        get
        {
            __target_switch
            {
            case cpp:
                return onlyHost(5041);
            default:
                return 5040;
            }
        }
    }

    int chooseNested()
    {
        __target_switch
        {
        case cpp:
            {
                __target_switch
                {
                case cpp:
                    return onlyHost(5051);
                default:
                    return 5050;
                }
            }
        default:
            return 5052;
        }
    }

    // `case cpp:` covers the only target that the class can reach, which leaves no target for
    // `default:`.
    int chooseInDefault()
    {
        __target_switch
        {
        case cpp:
            return 5061;
        default:
            return onlyHost(5060);
        }
    }
}

// `HostChooser` is a struct, which requires nothing by itself, so its members get `cpu_host_cpp`
// from the attribute.
[require(cpu_host_cpp)]
struct HostChooser
{
    int choose()
    {
        __target_switch
        {
        case cpp:
            return onlyHost(5071);
        default:
            return 5070;
        }
    }
}

[require(cpu_host_cpp)]
int chooseNested()
{
    __target_switch
    {
    case cpp:
        {
            __target_switch
            {
            case cpp:
                return onlyHost(5081);
            default:
                return 5080;
            }
        }
    default:
        return 5082;
    }
}

RWStructuredBuffer<int> outputBuffer;

// HOST-DAG: onlyHost{{.*}}(int(5011))
// HOST-DAG: onlyHost{{.*}}(int(5021))
// HOST-DAG: onlyHost{{.*}}(int(5031))
// HOST-DAG: onlyHost{{.*}}(int(5041))
// HOST-DAG: onlyHost{{.*}}(int(5051))
// HOST-DAG: return int(5061)
// HOST-DAG: onlyHost{{.*}}(int(5071))
// HOST-DAG: onlyHost{{.*}}(int(5081))
[numthreads(1, 1, 1)]
void computeMain()
{
    Chooser chooser = new Chooser();
    HostChooser hostChooser;
    outputBuffer[0] = chooser.value;
    outputBuffer[1] = chooser.choose();
    outputBuffer[2] = Chooser.chooseStatic();
    outputBuffer[3] = chooser.choice;
    outputBuffer[4] = chooser.chooseNested();
    outputBuffer[5] = chooser.chooseInDefault();
    outputBuffer[6] = hostChooser.choose();
    outputBuffer[7] = chooseNested();
}
