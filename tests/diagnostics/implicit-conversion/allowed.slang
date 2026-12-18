//TEST:SIMPLE(diag=CHECK,exit-code=0):

// The implicit conversions that the language reference lists as allowed produce no diagnostic, and
// neither does any explicit conversion.
// (Language reference: expressions-conversions.md, "Implicit Type Conversion".)

interface IThing { int get(); }
struct Thing : IThing { int get() { return 1; } }

enum Color : uint { Red, Green }

void takeUnsized(int a[]) {}
void takeThing(IThing t) {}
void takeOptional(Optional<int> o) {}

void implicitConversions(
    bool b,
    int8_t i8,
    uint8_t u8,
    int i,
    uint u,
    half h,
    float f,
    int3 iv,
    half3 hv,
    float3 fv,
    float2x2 fm,
    float4 f4,
    vector<BFloat16, 4> bv,
    vector<FloatE4M3, 4> e43,
    vector<FloatE5M2, 4> e52,
    Thing thing,
    Color color)
{
    // `bool` to an integer type (Slang 2018–2026; bool-to-int.slang covers Slang 202c).
    int b1 = b;
    uint64_t b2 = b;
    int b3 = b + b;

    // Integer widening with the same signedness.
    int a1 = i8;
    int64_t a2 = i;
    uint a3 = u8;
    uint64_t a4 = u;
    int64_t3 a5 = iv;

    // Floating-point widening outside operator operands and invocation arguments.
    float a6 = h;
    double a7 = h;
    double a8 = f;
    float3 a9 = hv;
    double3 a10 = fv;
    double2x2 a11 = fm;

    // The `BFloat16`, `FloatE4M3` and `FloatE5M2` element types follow the same floating-point
    // widening rules. An operand widened to a type other than `double` is not diagnosed either.
    float4 c1 = bv;
    double4 c2 = bv;
    half4 c3 = e43;
    half4 c4 = e52;
    vector<BFloat16, 4> c5 = e43;
    float4 c6 = f4 + bv;

    // Scalar to vector and scalar to matrix.
    int3 a12 = i;
    float3 a13 = f;
    float2x2 a14 = f;

    // A type to an interface it conforms to.
    IThing a15 = thing;
    takeThing(thing);

    // `none` or a value to `Optional`.
    Optional<int> a16 = none;
    Optional<int> a17 = i;
    takeOptional(i);

    // `nullptr` to a pointer type.
    int* a18 = nullptr;

    // Sized array to unsized array.
    int arr[4] = { 1, 2, 3, 4 };
    takeUnsized(arr);

    // `enum` to its tag type.
    uint a19 = color;

    // Initializer list to a type with a matching initializer.
    int2 a20 = { 1, 2 };
    float3 a21 = { f, f, f };
}

void explicitConversions(bool b, int i, uint u, int64_t i64, float f, double d, int3 iv, float3 fv)
{
    float e1 = float(b);
    int e2 = int(b);
    bool e3 = bool(i);
    int16_t e4 = int16_t(i);
    uint e5 = uint(i);
    uint64_t e6 = uint64_t(i);
    half e7 = half(i);
    float e8 = (float)i;
    double e9 = double(i64);
    bool e10 = bool(f);
    int e11 = int(f);
    half e12 = half(d);
    float e13 = float(d);
    float3 e14 = float3(iv);
    int3 e15 = int3(fv);
}
