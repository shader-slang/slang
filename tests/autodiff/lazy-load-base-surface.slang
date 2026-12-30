// Ordinary type lookup and conformance synthesis need these declarations
// before any explicit differentiation expression is checked.
//TEST:SIMPLE:

struct PlainTensorTypes
{
    TensorView<float> view;
    DiffTensorView<float> diffView;
    TorchTensor<float> tensor;
}

struct PlainAggregate : IDifferentiable
{
    float values[2];
    Optional<float> optionalValue;
    Conditional<float, true> enabledValue;
    Conditional<float, false> disabledValue;
}

PlainAggregate.Differential makeDifferential()
{
    return PlainAggregate.dzero();
}

float useAutodiffHelpersWithoutDifferentiating(float value)
{
    var pair = diffPair(value, 1.0);
    updatePrimal(pair, value + 1.0);
    updateDiff(pair, 2.0);
    updatePair(pair, value + 2.0, 3.0);
    let values = makeArrayFromElement<float, 2>(pair.p);
    return detach(values[0]);
}
