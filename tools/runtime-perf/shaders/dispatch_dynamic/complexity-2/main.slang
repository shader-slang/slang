// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
[anyValueSize(16)] interface IMaterial { float eval(float x); };
struct Material0 : IMaterial { float eval(float x) { return x * 0.75 + 1.0 * 0.005; } };
struct Material1 : IMaterial { float eval(float x) { return x * 0.75 + 2.0 * 0.005; } };
float genericEval<T : IMaterial>(T m, float x) { return m.eval(x); }
float evaluate(uint id, float x) {
    IMaterial m;
    switch (id) {
    case 0: m = Material0(); break;
    case 1: m = Material1(); break;
    default: m = Material0(); break;
    }
    return m.eval(x);
}

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = inputData[i];
    x = evaluate((i + 0) % 2, x);
    x = evaluate((i + 1) % 2, x);
    outputData[i] = x;
}
