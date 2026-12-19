//TEST:SIMPLE(diag=CHECK):-target hlsl -entry main

// The parameter's user-defined semantic makes it a varying parameter, which the front end
// rejects on a stage with no varying inputs before parameter binding runs.
//CHECK: E38049
[shader("intersection")]
void main(out float3 x : MY_SEMANTIC)
//CHECK:             ^ entry point parameter 'x' cannot be varying on the 'intersection' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic (resource types are uniform by default)
{
    x = float3(0.0);
}
