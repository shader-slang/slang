// Tests that the debugger shows reference parameters through the storage they refer to.
//TEST:SPVDB_DEBUGGER(filecheck=SPVDB): -entry main -stage compute
//TEST:SPVDB_DEBUGGER(filecheck=SPVDB): -entry main -stage compute -O1

[noinline]
void accumulate(inout uint total, out uint previous, uint amount)
{
    previous = total;            // line 8
    total = total + amount;      // line 9
}                                // line 10

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uniform RWStructuredBuffer<uint> input,
          uniform RWStructuredBuffer<uint> output)
{
    uint sum = input[0];
    uint before;
    accumulate(sum, before, input[1]);
    output[0] = sum;
    output[1] = before;
}

// SPVDB-CMD: descriptor 0 0 [5, 3]
// SPVDB-CMD: descriptor 0 1 [0, 0]
// SPVDB-CMD: break reference-parameters.slang 8
// SPVDB-CMD: run
// SPVDB-CMD: locals
// SPVDB-CMD: step
// SPVDB-CMD: locals
// SPVDB-CMD: step
// SPVDB-CMD: locals
// SPVDB-CMD: run
// SPVDB-CMD: read 0 1

// `total` holds the caller's value on entry, and each write through a parameter is visible
// on the next line.
// SPVDB: stopped: Breakpoint
// SPVDB: local: total = 5
// SPVDB: stopped: Step
// SPVDB: local: previous = 5
// SPVDB: local: total = 5
// SPVDB: stopped: Step
// SPVDB: local: previous = 5
// SPVDB: local: total = 8
// SPVDB: stopped: EntryFinished
// SPVDB: read[0][1]: [8, 5]
