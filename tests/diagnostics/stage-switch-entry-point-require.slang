//TEST:SIMPLE(diag=CHECK):-target host-cpp

// An entry point that has a `[require(...)]` attribute declares its stage as part of what it
// requires, and a `case` of a `__stage_switch` in it is judged against that requirement. An entry
// point with no `[require(...)]` declares no requirement, so its stage is not part of one.

// `withRequirement` is a compute entry point that requires host C++, so it can never select a
// case for the fragment stage, and the case is reported.
[shader("compute")]
[numthreads(1, 1, 1)]
[require(cpu_host_cpp)]
void withRequirement()
/*CHECK:
     ^^^^^^^^^^^^^^^ see definition of 'withRequirement'
*/
{
    __stage_switch
    {
    case fragment:
//CHECK: ^^^^^^^^ conflicting capability requirement
//CHECK: ^^^^^^^^ that is conflicting with the 'enclosing function's current capability requirement '{compute + cpu_host_cpp}'
        return;
    default:
        return;
    }
}

// `withRequirementOwnStage` has the same requirement and names its own stage, which the
// requirement reaches, so the switch is accepted.
[shader("compute")]
[numthreads(1, 1, 1)]
[require(cpu_host_cpp)]
void withRequirementOwnStage()
{
    __stage_switch
    {
    case compute:
        return;
    default:
        return;
    }
}

// `withoutRequirement` has the switch that `withRequirement` has and no `[require(...)]`, so
// the case for the fragment stage is accepted.
[shader("compute")]
[numthreads(1, 1, 1)]
void withoutRequirement()
{
    __stage_switch
    {
    case fragment:
        return;
    default:
        return;
    }
}
