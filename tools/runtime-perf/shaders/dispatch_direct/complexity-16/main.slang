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
struct Material4 : IMaterial { float eval(float x) { return x * 0.75 + 5.0 * 0.005; } };
struct Material5 : IMaterial { float eval(float x) { return x * 0.75 + 6.0 * 0.005; } };
struct Material6 : IMaterial { float eval(float x) { return x * 0.75 + 7.0 * 0.005; } };
struct Material7 : IMaterial { float eval(float x) { return x * 0.75 + 8.0 * 0.005; } };
struct Material8 : IMaterial { float eval(float x) { return x * 0.75 + 9.0 * 0.005; } };
struct Material9 : IMaterial { float eval(float x) { return x * 0.75 + 10.0 * 0.005; } };
struct Material10 : IMaterial { float eval(float x) { return x * 0.75 + 11.0 * 0.005; } };
struct Material11 : IMaterial { float eval(float x) { return x * 0.75 + 12.0 * 0.005; } };
struct Material12 : IMaterial { float eval(float x) { return x * 0.75 + 13.0 * 0.005; } };
struct Material13 : IMaterial { float eval(float x) { return x * 0.75 + 14.0 * 0.005; } };
struct Material14 : IMaterial { float eval(float x) { return x * 0.75 + 15.0 * 0.005; } };
struct Material15 : IMaterial { float eval(float x) { return x * 0.75 + 16.0 * 0.005; } };
float genericEval<T : IMaterial>(T m, float x) { return m.eval(x); }
float evaluate(uint id, float x) {
    switch (id) {
    case 0: return Material0().eval(x);
    case 1: return Material1().eval(x);
    case 2: return Material2().eval(x);
    case 3: return Material3().eval(x);
    case 4: return Material4().eval(x);
    case 5: return Material5().eval(x);
    case 6: return Material6().eval(x);
    case 7: return Material7().eval(x);
    case 8: return Material8().eval(x);
    case 9: return Material9().eval(x);
    case 10: return Material10().eval(x);
    case 11: return Material11().eval(x);
    case 12: return Material12().eval(x);
    case 13: return Material13().eval(x);
    case 14: return Material14().eval(x);
    case 15: return Material15().eval(x);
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
    x = evaluate((i + 0) % 16, x);
    x = evaluate((i + 1) % 16, x);
    x = evaluate((i + 2) % 16, x);
    x = evaluate((i + 3) % 16, x);
    x = evaluate((i + 4) % 16, x);
    x = evaluate((i + 5) % 16, x);
    x = evaluate((i + 6) % 16, x);
    x = evaluate((i + 7) % 16, x);
    x = evaluate((i + 8) % 16, x);
    x = evaluate((i + 9) % 16, x);
    x = evaluate((i + 10) % 16, x);
    x = evaluate((i + 11) % 16, x);
    x = evaluate((i + 12) % 16, x);
    x = evaluate((i + 13) % 16, x);
    x = evaluate((i + 14) % 16, x);
    x = evaluate((i + 15) % 16, x);
    outputData[i] = x;
}
