//TEST:SIMPLE: -experimental-feature -entry M<P> -stage miss -no-codegen
//TEST:SIMPLE: -experimental-feature -entry M<P>.invoke -stage miss -no-codegen
//TEST:SIMPLE(filecheck=WARNING): -experimental-feature -entry ValueMiss<1.5> -stage miss -no-codegen
//TEST:SIMPLE(filecheck=WARNING): -experimental-feature -entry ValueMiss<1.5>.invoke -stage miss -no-codegen
//TEST:SIMPLE(filecheck=ERROR,exit-code=2): -experimental-feature -entry ValueMiss<1.5> -stage miss -no-codegen -warnings-as-errors all
//TEST:SIMPLE(filecheck=ERROR,exit-code=2): -experimental-feature -entry ValueMiss<1.5>.invoke -stage miss -no-codegen -warnings-as-errors all

import slang.raytracing.portable;

struct P {}
struct R {}

struct TraceContext : rt::ITraceContext
{
    typealias AccelerationStructure = rt::AccelerationStructure;
    typealias Motion = rt::NoMotion;
}

struct MissContext<PayloadType> : rt::IPayloadContext
{
    typealias TraceContext = ::TraceContext;
    typealias Payload = PayloadType;
    typealias Record = R;
}

// `M<P>` chooses `P` for `PayloadType`. The `-no-codegen` test checks that this succeeds.
// Selecting `M` and then supplying `-specialize P` is deferred to #13800.
struct M<PayloadType> : rt::IMissShader
{
    typealias Context = MissContext<PayloadType>;

    static void invoke(in rt::MissInput<Context> input) {}
}

// The tests pass 1.5 to the integer parameter N below. That conversion produces a warning,
// or an error with -warnings-as-errors. The command-line diagnostic has no source location.
// The converted argument still identifies the stage, so one conversion diagnostic explains
// the failure.
struct ValueMiss<let N : int> : rt::IMissShader
//WARNING: warning[E30081]: implicit conversion not recommended
//ERROR: error[E30081]: implicit conversion not recommended
//ERROR-NOT: error[E30081]
//ERROR-NOT: error[E38000]
{
    typealias Context = MissContext<P>;
    static void invoke(in rt::MissInput<Context> input) {}
}
