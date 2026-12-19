// Calling Bad.invoke through a generic interface constraint must retain its anyhit requirement.
// The selected entry point is rejected (issue #13995).
//TEST:SIMPLE(filecheck=GENERIC,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=0
//TEST:SIMPLE(filecheck=GENERIC,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=0 -std 2026
//GENERIC: error[E361

// Direct calls and calls through an ordinary helper already reject the same stage mismatch.
//TEST:SIMPLE(filecheck=CONTROL,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=1
//TEST:SIMPLE(filecheck=CONTROL,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=1 -std 2026
//TEST:SIMPLE(filecheck=CONTROL,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=2
//TEST:SIMPLE(filecheck=CONTROL,exit-code=2): -entry main -target hlsl -no-codegen -DCALL_MODE=2 -std 2026
//CONTROL: error[E36107]: unavailable features in entry point

interface IFoo
{
    static void invoke();
}

struct Bad : IFoo
{
    static void invoke()
    {
        IgnoreHit();
    }
}

void forward<T : IFoo>()
{
    T::invoke();
}

void forwardDirectly()
{
    Bad::invoke();
}

[shader("miss")]
void main()
{
#if CALL_MODE == 0
    forward<Bad>();
#elif CALL_MODE == 1
    Bad::invoke();
#else
    forwardDirectly();
#endif
}
