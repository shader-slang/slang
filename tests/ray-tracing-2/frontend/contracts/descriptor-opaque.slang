//DIAGNOSTIC_TEST:SIMPLE(diag=RESOURCES): -experimental-feature -entry main -stage compute -target hlsl -DTEST_RESOURCES
//DIAGNOSTIC_TEST:SIMPLE(diag=CALL): -experimental-feature -entry main -stage compute -target hlsl -DTEST_CALL
//DIAGNOSTIC_TEST:SIMPLE(diag=ARGUMENT): -experimental-feature -entry main -stage compute -target hlsl -DTEST_ARGUMENT
//DIAGNOSTIC_TEST:SIMPLE(diag=INITIALIZER): -experimental-feature -entry main -stage compute -target hlsl -DTEST_INITIALIZER
//TEST:SIMPLE(filecheck=OPTIONAL): -experimental-feature -entry main -stage compute -target hlsl -DTEST_OPTIONAL

import slang.raytracing.portable;

struct TestTraceContext : rt::ITraceContext
{
    typealias AccelerationStructure = rt::AccelerationStructure;
    typealias Motion = rt::NoMotion;
}

struct Schema : rt::ITraceProgramSchema
{
    typealias TraceContext = TestTraceContext;
    typealias HitGroups = rt::EmptyHitGroupList;
    typealias MissShaders = rt::EmptyMissShaderList;
    typealias CallableShaders = rt::EmptyCallableShaderList;
}

// A descriptor may be bound directly or as part of a parameter block.
rt::TraceProgramDescriptor<Schema> descriptor;

struct Bindings
{
    rt::TraceProgramDescriptor<Schema> descriptor;
}
ParameterBlock<Bindings> bindings;

#ifdef TEST_OPTIONAL
// Optional<T> may wrap an opaque type, including a trace-program descriptor.
Optional<rt::TraceProgramDescriptor<Schema>> optionalDescriptor;
// OPTIONAL-NOT: error[E
// OPTIONAL: void main()
#endif

[numthreads(1, 1, 1)]
void main()
{
#ifdef TEST_RESOURCES
    descriptor.resources;
/*RESOURCES:
               ^^^^^^^^^ member not found
               ^^^^^^^^^ 'resources' is not a member of 'rt.TraceProgramDescriptor<Schema>'.
*/
#elif defined(TEST_CALL)
    rt::TraceProgramDescriptor<Schema> fromCall = rt::TraceProgramDescriptor<Schema>();
/*CALL:
                                                                                    ^ cannot use initializer list for type 'rt.TraceProgramDescriptor<Schema>'
*/
#elif defined(TEST_ARGUMENT)
    rt::TraceProgramDescriptor<Schema> fromArgument = rt::TraceProgramDescriptor<Schema>(0);
/*ARGUMENT:
                                                                                        ^ cannot use initializer list for type 'rt.TraceProgramDescriptor<Schema>'
                                                                                        ^ too many initializers in initializer list
                                                                                        ^ too many initializers (expected 0, got 1)
*/
#elif defined(TEST_INITIALIZER)
    rt::TraceProgramDescriptor<Schema> fromInitializer = {};
/*INITIALIZER:
                                                         ^ cannot use initializer list for type 'rt.TraceProgramDescriptor<Schema>'
*/
#endif
}
