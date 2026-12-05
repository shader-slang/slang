// These declarations are part of the eager language surface: plain kernels use the tensor types,
// plain code calls these helpers, and aggregate conformance synthesis needs the Array and Optional
// extensions before any supplement declaration is available. This test verifies that the surface
// remains usable after the split. It does not assert that every use leaves the supplement unloaded:
// concrete `IDifferentiable` conformance synthesizes differentiable members and therefore triggers
// a load, as pinned by `lazyAutodiffConcreteDifferentiableConformanceLoadsSupplement`.
//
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
