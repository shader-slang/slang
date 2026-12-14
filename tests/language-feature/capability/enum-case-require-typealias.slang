//DIAGNOSTIC_TEST:SIMPLE(diag=DEFINITION,non-exhaustive):-target hlsl -DTEST_DEFINITION
//DIAGNOSTIC_TEST:SIMPLE(diag=ARGUMENT,non-exhaustive):-target hlsl -DTEST_ARGUMENT
//DIAGNOSTIC_TEST:SIMPLE(diag=DEFAULT,non-exhaustive):-target hlsl -DTEST_DEFAULT
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -entry main -stage compute -emit-spirv-directly -warnings-as-errors all

enum Mode
{
    [require(hlsl)] A = 0,
}

struct Holder<let V : Mode> { int value; }
[require(hlsl)] struct HlslOnly { int value; }

#if defined(TEST_DEFINITION)
// Even on HLSL, an alias cannot add a requirement that its expanded type loses.
[require(hlsl)]
typealias RestrictedFloat = float;
//DEFINITION: type alias introduces a capability requirement

// The specialized type stores the value 0, so the reference to A would disappear.
typealias Selected = Holder<Mode.A>;
//DEFINITION: type alias introduces a capability requirement

void local()
{
    // A local alias loses the same reference, even if nobody uses the alias.
    typealias Local = Holder<Mode.A>;
    //DEFINITION: type alias introduces a capability requirement
}
#elif defined(TEST_ARGUMENT)
// The use below loses Mode.A when the identity conversion becomes just x.
typealias S<let V : Mode> = float;
//ARGUMENT: type alias introduces a capability requirement
float convert(float x) { return S<Mode.A>(x); }
//ARGUMENT: see using of 'S'
#elif defined(TEST_DEFAULT)
// The bare name selects the default. Expanding it to float drops the reference to A.
typealias S<let V : Mode = Mode.A> = float;
//DEFAULT: type alias introduces a capability requirement
S value;
//DEFAULT: see using of 'S'
#else
// An alias may repeat a requirement already carried by the expanded type.
[require(hlsl)] typealias Same = HlslOnly;
// The expanded type already requires HLSL, even when declared after the alias.
typealias Covered = HlslHolder<Mode.A>;
[require(hlsl)] struct HlslHolder<let V : Mode> { int value; }

typealias Keep<T> = T;
Keep<HlslOnly> keep(HlslOnly x) { return x; }

typealias S<let V : Mode = Mode.A> = float;
typealias Portable = Holder<Mode(0)>;
RWStructuredBuffer<float> outputBuffer;

// SPIRV: OpEntryPoint GLCompute
[numthreads(1, 1, 1)]
void main()
{
    // The integer conversion does not name A, even though its value is also zero.
    Portable p = { 7 };
    outputBuffer[0] = S<Mode(0)>(float(p.value));
}
#endif
