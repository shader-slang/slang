//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry namedWidth
//DIAGNOSTIC_TEST:SIMPLE(diag=NAMED,non-exhaustive):-target spirv -stage compute -entry namedWidth
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -stage compute -entry convertedWidth -emit-spirv-directly -warnings-as-errors all

enum Mode
{
    [require(hlsl)] Width = 8,
}

// HLSL: numthreads(8, 1, 1)
[numthreads(int(Mode.Width), 1, 1)]
void namedWidth()
//NAMED: entrypoint 'namedWidth' uses features that are not available
{}

// SPIRV: OpExecutionMode {{.*}} LocalSize 8 1 1
[numthreads(int(Mode(8)), 1, 1)]
void convertedWidth()
{}
