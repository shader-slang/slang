//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK):-render-feature cooperative-vector -output-using-type
//TEST:COMPARE_COMPUTE(targets=dx12, filecheck-buffer=CHECK):-render-feature cooperative-vector -output-using-type -profile cs_6_9 -Xdxc -Vd
// The cpu leg is omitted: the CPU backend's generated C++ for this autodiff-transformed
// float-to-half CoopVec conversion is rejected by clang, the compiler slang-test uses —
// a pre-existing gap unrelated to this change.
//TEST:COMPARE_COMPUTE(targets=cuda, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -profile sm_6_10 -entry computeMain -stage compute

// CHECK: type: float
// CHECK-NEXT: 1.000000
// CHECK-NEXT: 2.000000
// CHECK-NEXT: 3.000000
// CHECK-NEXT: 4.000000
// CHECK-NEXT: 5.000000
// CHECK-NEXT: 6.000000
// CHECK-NEXT: 7.000000
// CHECK-NEXT: 8.000000

// The backward propagation of the precision-converting constructor must consume the
// incoming gradient: the half-precision differential is produced by converting the
// float one, not by zero-filling. Before the fix the HLSL body of `copyFrom` was an
// opaque `__intrinsic_asm` assignment, so the transcriber could not see through it and
// materialized a zero differential instead.
// HLSL: void s_bwdProp_W_x24init_{{[0-9]+}}(out W_{{[0-9]+}} {{.*}}, W_{{[0-9]+}} {{.*}})
// HLSL: {{.*}}vector<half,8>({{.*}})

// A struct wrapping a CoopVec to make it differentiable, converting precision through
// CoopVec's conversion constructor (the user-library pattern from the issue).
struct W<T : __BuiltinFloatingPointType, let N : int> : IDifferentiable
{
    typealias Differential = W<T, N>;
    CoopVec<T, N> cv;

    __init(no_diff CoopVec<T, N> x) { cv = x; }

    [BackwardDifferentiable]
    __init<S : __BuiltinFloatingPointType>(W<S, N> x) { cv = CoopVec<T, N>(x.cv); }

    [BackwardDifferentiable] static Differential dzero() { return W<T, N>(CoopVec<T, N>(T(0))); }
    [BackwardDifferentiable] static Differential dadd(Differential a, Differential b) { return W<T, N>(a.cv + b.cv); }
    [BackwardDifferentiable] static Differential dmul<U : __BuiltinRealType>(U s, Differential d) { return W<T, N>(d.cv * __realCast<T>(s)); }

    [BackwardDerivative(get_bwd)]
    static T get(W<T, N> x, int i) { return x.cv[i]; }
    static void get_bwd(inout DifferentialPair<W<T, N>> x, int i, T.Differential g)
    {
        var d = CoopVec<T, N>(T(0));
        d[i] = __slang_noop_cast<T>(g);
        x = diffPair(x.p, W<T, N>(d));
    }
}

static const int N = 8;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=g_grad
RWStructuredBuffer<float> g_grad;

[BackwardDifferentiable]
float f(W<half, N> x)
{
    let y = W<float, N>(x);
    float s = 0;
    [ForceUnroll]
    for (int i = 0; i < N; ++i)
        s += W<float, N>::get(y, i) * float(i + 1);
    return s;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var p = diffPair(W<half, N>(CoopVec<half, N>(half(2))));
    bwd_diff(f)(p, 1.0f);
    [ForceUnroll]
    for (int i = 0; i < N; ++i)
        g_grad[i] = float(p.d.cv[i]);
}
