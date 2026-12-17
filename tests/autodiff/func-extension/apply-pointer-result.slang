//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -xslang -experimental-feature

//TEST_INPUT:ubuffer(data=[2.0 0.0 1.0 0.0 0.0 0.0 0.0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

struct Slot : IDifferentiablePtrType
{
    typealias Differential = Slot;
    uint index;
}

// Slots 0 and 1 hold the input and its triple. Slots 2 and 3 hold their gradients.
Slot triple(Slot input)
{
    outputBuffer[6] += 1.0f;
    outputBuffer[1] = 3.0f * outputBuffer[input.index];
    return Slot(1);
}

struct TripleContext
{
    Slot inputGradient;
    Slot resultGradient;

    void operator()(__none_t unused)
    {
        outputBuffer[inputGradient.index] += 3.0f * outputBuffer[resultGradient.index];
    }
}

__func_extension __apply(triple)(DifferentialPtrPair<Slot> input)
    -> Tuple<DifferentialPtrPair<Slot>, TripleContext>
{
    let result = DifferentialPtrPair<Slot>(triple(input.p), Slot(3));
    return makeTuple(result, TripleContext(input.d, result.d));
}

float readSlot(Slot slot) { return outputBuffer[slot.index]; }

__func_extension bwd_diff(readSlot)(DifferentialPtrPair<Slot> slot, float seed) -> void
{
    outputBuffer[slot.d.index] += seed;
}

// Each wrapper must preserve the result pair and the pending backward call,
// even though neither signature mentions a differentiable value.
extension Slot
{
    [BackwardDifferentiable]
    Slot inner() { return triple(this); }
}

[BackwardDifferentiable]
Slot outer(Slot x) { return x.inner(); }

[BackwardDifferentiable]
float objective(Slot x) { return readSlot(outer(x)); }

[numthreads(1, 1, 1)]
void computeMain()
{
    let input = DifferentialPtrPair<Slot>(Slot(0), Slot(2));
    let applied = __apply(Slot::inner)(input);
    outputBuffer[4] = float(applied._0.p.index);
    outputBuffer[5] = float(applied._0.d.index);

    bwd_diff(objective)(input, 4.0f);
    // readSlot adds 4 to slot 3. TripleContext then adds 3 * 4 to slot 2.
    // CHECK: 2.0
    // CHECK: 6.0
    // CHECK: 13.0
    // CHECK: 4.0
    // CHECK: 1.0
    // CHECK: 3.0
    // The explicit apply and bwd_diff each run triple once. Recomputing the
    // result pair in the backward pass would repeat its side effects.
    // CHECK: 2.0
}
