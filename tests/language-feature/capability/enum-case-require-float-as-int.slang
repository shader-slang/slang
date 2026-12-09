//TEST:SIMPLE(filecheck=LITERAL):-target hlsl -entry literalMain -stage compute
//TEST:SIMPLE(filecheck=CONVERTED):-target hlsl -entry convertedMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=LITERAL_CAP,non-exhaustive):-target spirv -entry literalMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CONVERTED_CAP,non-exhaustive):-target spirv -entry convertedMain -stage compute
//TEST:SIMPLE(filecheck=DISCARD):-target hlsl -entry discardMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=DISCARD_CAP,non-exhaustive):-target spirv -entry discardMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -entry numericMain -stage compute -emit-spirv-directly -warnings-as-errors all

enum Mode { [require(hlsl)] A = 0 }
typealias PickFloat<let V : Mode> = float;
RWStructuredBuffer<int> outputBuffer;

// LITERAL: 1065353216
[numthreads(1, 1, 1)]
void literalMain()
//LITERAL_CAP: entrypoint 'literalMain' uses features that are not available
{
    outputBuffer[0] = __floatAsInt(PickFloat<Mode.A>(1.0f));
}

// CONVERTED: 1073741824
[numthreads(1, 1, 1)]
void convertedMain()
//CONVERTED_CAP: entrypoint 'convertedMain' uses features that are not available
{
    outputBuffer[0] = __floatAsInt(PickFloat<Mode.A>(2));
}

void func()
{
    __floatAsInt(PickFloat<Mode.A>(1.0f));
}

// DISCARD: void discardMain(
[numthreads(1, 1, 1)]
void discardMain()
//DISCARD_CAP: entrypoint 'discardMain' uses features that are not available
{
    func();
}

// SPIRV: OpEntryPoint GLCompute
[numthreads(1, 1, 1)]
void numericMain()
{
    outputBuffer[0] = __floatAsInt(PickFloat<Mode(0)>(1.0f));
    // The outer bit cast accepts float(integer literal) as a compile-time operand.
    outputBuffer[1] = __floatAsInt(float(__floatAsInt(0.0f)));
}
