//DIAGNOSTIC_TEST:SIMPLE(diag=DECLARATION): -experimental-feature -ignore-capabilities -no-codegen -DTEST_DECLARATION
//DIAGNOSTIC_TEST:SIMPLE(diag=NESTED): -experimental-feature -ignore-capabilities -no-codegen -DTEST_NESTED
//DIAGNOSTIC_TEST:SIMPLE(diag=GENERIC_CONTEXT): -experimental-feature -ignore-capabilities -no-codegen -DTEST_GENERIC_CONTEXT
//DIAGNOSTIC_TEST:SIMPLE(diag=CAST): -experimental-feature -ignore-capabilities -no-codegen -DTEST_CAST
//DIAGNOSTIC_TEST:SIMPLE(diag=CONSTRUCTOR): -experimental-feature -ignore-capabilities -no-codegen -DTEST_CONSTRUCTOR
//TEST:SIMPLE: -experimental-feature -ignore-capabilities -no-codegen -DTEST_NONE

import slang.raytracing.portable;

struct TraceContext : rt::ITraceContext
{
    typealias AccelerationStructure = rt::AccelerationStructure;
    typealias Motion = rt::NoMotion;
}

struct Context : rt::IPayloadContext
{
    typealias TraceContext = ::TraceContext;
    typealias Payload = uint;
    typealias Record = uint;
}

typealias Input = rt::MissInput<Context>;

#if defined(TEST_DECLARATION)
// Optional<T> may wrap an opaque type, but a local of that type would still store the stage
// input, so wrapping an existing input is invalid.
void wrapExistingInput(in Input input)
{
    Optional<Input> maybe = input;
/*DECLARATION:
                    ^^^^^ storage of a structural ray-tracing stage input
                    ^^^^^ ray-tracing stage input type 'Optional<rt.MissInput<Context>>' may only be used as an 'in' parameter or an initialized local copy
*/
}
#elif defined(TEST_NESTED)
Optional<Optional<Input>> nested;
/*NESTED:
                          ^^^^^^ storage of a structural ray-tracing stage input
                          ^^^^^^ ray-tracing stage input type 'Optional<Optional<rt.MissInput<Context>>>' may only be used as an 'in' parameter or an initialized local copy
*/
#elif defined(TEST_GENERIC_CONTEXT)
// The context may remain generic, but this is already known to be a stage input type.
void wrapGenericContext<C : rt::IPayloadContext>(in rt::MissInput<C> input)
{
    Optional<rt::MissInput<C>> maybe = input;
/*GENERIC_CONTEXT:
                               ^^^^^ storage of a structural ray-tracing stage input
                               ^^^^^ ray-tracing stage input type 'Optional<rt.MissInput<C>>' may only be used as an 'in' parameter or an initialized local copy
*/
}
#elif defined(TEST_CAST)
void castInput(in Input input)
{
    // `as` produces Optional<Input>, so the local stores a stage input.
    let maybe = input as Input;
/*CAST:
        ^^^^^ storage of a structural ray-tracing stage input
        ^^^^^ ray-tracing stage input type 'Optional<rt.MissInput<Context>>' may only be used as an 'in' parameter or an initialized local copy
*/
}
#else
interface IInputCarrier
{
    associatedtype Item;
}

struct InputCarrier : IInputCarrier
{
    typealias Item = Input;
}

#if defined(TEST_CONSTRUCTOR)
typealias Maybe<T : IInputCarrier> = Optional<T.Item>;

void aliasConstructor(in Input input)
{
    // The alias can name Optional<T.Item>; the local still cannot store Optional<Input>.
    let maybe = Maybe<InputCarrier>(input);
/*CONSTRUCTOR:
        ^^^^^ storage of a structural ray-tracing stage input
        ^^^^^ ray-tracing stage input type 'Optional<rt.MissInput<Context>>' may only be used as an 'in' parameter or an initialized local copy
*/
}
#else
void consume<T : IInputCarrier>(Optional<T.Item> input) {}

void createAbsentInput()
{
    // T.Item was unknown in consume's declaration; this call resolves it to Input. An absent
    // Optional<Input> passed by value stores no stage input, so the call is accepted.
    consume<InputCarrier>(none);
}
#endif
#endif
