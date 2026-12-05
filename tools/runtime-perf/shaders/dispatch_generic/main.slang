// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
[anyValueSize(16)] interface IMaterial { float eval(float x); };
struct Material0 : IMaterial { float eval(float x) { return x * 0.75 + 1.0 * 0.005; } };
struct Material1 : IMaterial { float eval(float x) { return x * 0.75 + 2.0 * 0.005; } };
struct Material2 : IMaterial { float eval(float x) { return x * 0.75 + 3.0 * 0.005; } };
struct Material3 : IMaterial { float eval(float x) { return x * 0.75 + 4.0 * 0.005; } };
float genericEval<T : IMaterial>(T m, float x) { return m.eval(x); }
float evaluate(uint id, float x) {
    switch (id) {
    case 0: return genericEval(Material0(), x);
    case 1: return genericEval(Material1(), x);
    case 2: return genericEval(Material2(), x);
    case 3: return genericEval(Material3(), x);
    default: return Material0().eval(x);
    }
}

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = inputData[i];
    x = evaluate((i + 0) % 4, x);
    x = evaluate((i + 1) % 4, x);
    x = evaluate((i + 2) % 4, x);
    x = evaluate((i + 3) % 4, x);
    outputData[i] = x;
}
