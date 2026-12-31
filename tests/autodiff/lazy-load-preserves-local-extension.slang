// Prime the extension cache while checking field signatures. The call to sin in
// the differentiable body loads the supplement before the second member lookup.
//
//TEST:SIMPLE:

struct LocalValue
{
    float value;
}

extension LocalValue
{
    static const int elementCount = 2;
}

struct UseExtensionBeforeAutodiff
{
    float values[LocalValue.elementCount];
}

[Differentiable]
float triggerSupplementLoad(float value)
{
    let result = sin(value);
    return result * float(LocalValue.elementCount);
}
