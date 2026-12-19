//TEST(compute):COMPARE_COMPUTE(filecheck-buffer=CHECK): -cpu -output-using-type

// The constraint solver fills a generic function's defaulted value parameter
// when the call omits it: overload inference turns the call into a partial
// application, and the solver's default-argument collection
// (`getGenericParamDefaultArgVal` in slang-check-constraint.cpp) folds the
// default through the parameter's declared type. The solver-folded default and
// an explicitly written argument must denote the identical type, so the
// nested-type readback through the returned value unifies with the explicit
// spelling.

struct Box<uint32_t N = 16>
{
    struct Tag
    {
        uint32_t t;
    }
    uint32_t data[N];
    Tag tags[N];
}

Box<N> makeBox<uint32_t N = 16>()
{
    Box<N> b;
    b.data[0] = 1;
    b.tags[0].t = 0;
    return b;
}

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Box<16>.Tag tg = makeBox().tags[0]; // N solver-filled from the default
    Box<16> x = makeBox();              // whole-struct spelling must unify too
    Box<> x2 = makeBox();              // `<>` spelling: pins the contract that the
                                        // omitted-argument fold records the param-typed
                                        // canonical form (contract-pinning: unification
                                        // can repair an untyped fold, so this is not
                                        // site-distinguishing coverage)
    outputBuffer[0] = int(tg.t) + int(x.data[0]) + int(x2.data[0]);
    // CHECK: 2
}
