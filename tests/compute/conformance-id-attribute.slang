// Test specifying conformance IDs at front-end compile time with the
// [__ConformanceID] and [__RequiresExplicitConformanceIDs] attributes.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// Dynamic dispatch requires the conformances to be registered as type-conformance
// components in the linkage. Registering them without an explicit ID is enough: each
// component re-lowers this same module's InheritanceDecls, so the witness tables it
// contributes already carry the [__ConformanceID(...)] decorations below, and the
// automatic ID assignment pass keeps them.
//TEST_INPUT: type_conformance PointLight:ILight
//TEST_INPUT: type_conformance SpotLight:ILight
// An override that agrees with the source-declared ID is a no-op, not a conflict:
// AmbientLight pins ID 5 in the source and the registration repeats the same 5.
//TEST_INPUT: type_conformance AmbientLight:ILight=5

//TEST_INPUT: set gOutputBuffer = out ubuffer(data=[0], stride=4)
RWStructuredBuffer<float> gOutputBuffer;

enum LightTypeID { Point = 1, Spot = 2 }

[__RequiresExplicitConformanceIDs]
[anyValueSize(16)]
interface ILight
{
    float intensity();
}

struct PointLight : [__ConformanceID(LightTypeID.Point)] ILight
{
    float power;
    __init(float power) { this.power = power; }
    float intensity() { return power * 2.0; }
}

struct SpotLight
{
    float power;
    __init(float power) { this.power = power; }
}

extension SpotLight : [__ConformanceID(LightTypeID.Spot)] ILight
{
    float intensity() { return power * 3.0; }
}

struct AmbientLight : [__ConformanceID(5)] ILight
{
    float power;
    __init(float power) { this.power = power; }
    float intensity() { return power * 5.0; }
}

// The converse of [__RequiresExplicitConformanceIDs] is allowed: an explicit ID
// may be specified even when the interface does not require one.
[anyValueSize(16)]
interface ILoud
{
    float volume();
}

struct LoudLight : [__ConformanceID(9)] ILoud
{
    float power;
    __init(float power) { this.power = power; }
    float volume() { return power * 7.0; }
}

//TEST_INPUT: type_conformance LoudLight:ILoud

// A single type may conform to multiple interfaces, carrying a distinct
// explicit conformance ID on each base of its inheritance clause.
struct DualLight : [__ConformanceID(11)] ILight, [__ConformanceID(13)] ILoud
{
    float power;
    __init(float power) { this.power = power; }
    float intensity() { return power * 11.0; }
    float volume() { return power * 13.0; }
}

//TEST_INPUT: type_conformance DualLight:ILight
//TEST_INPUT: type_conformance DualLight:ILoud

// An alias spelling of an interface is resolved to the interface itself, so the ID is
// registered against ILight (and dispatching on it uses the ILight ID space).
typedef ILight LightAlias;
struct AliasLight : [__ConformanceID(4)] LightAlias
{
    float power;
    __init(float power) { this.power = power; }
    float intensity() { return power * 3.0; }
}

//TEST_INPUT: type_conformance AliasLight:ILight

// ID 0 is legal — only -1 is reserved ("no explicit ID") on the API paths.
struct ZeroLight : [__ConformanceID(0)] ILoud
{
    float power;
    __init(float power) { this.power = power; }
    float volume() { return power * 4.0; }
}

//TEST_INPUT: type_conformance ZeroLight:ILoud

// The duplicate-ID check is keyed per interface, so the same numeric ID as
// DualLight's ILight ID may be reused on ILoud.
struct ReuseLight : [__ConformanceID(11)] ILoud
{
    float power;
    __init(float power) { this.power = power; }
    float volume() { return power * 6.0; }
}

//TEST_INPUT: type_conformance ReuseLight:ILoud

// A conformance without an explicit ID receives an automatically assigned one,
// allocated around the IDs pinned above (ILoud already uses 0, 9, 11, 13, so this
// one lands on 1).
struct AutoLight : ILoud
{
    float power;
    __init(float power) { this.power = power; }
    float volume() { return power * 8.0; }
}

//TEST_INPUT: type_conformance AutoLight:ILoud

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    ILight l0 = createDynamicObject<ILight, PointLight>(uint(LightTypeID.Point), PointLight(1.0));
    ILight l1 = createDynamicObject<ILight, SpotLight>(uint(LightTypeID.Spot), SpotLight(2.0));
    ILight l2 = createDynamicObject<ILight, AmbientLight>(5, AmbientLight(3.0));
    ILoud l3 = createDynamicObject<ILoud, LoudLight>(9, LoudLight(4.0));
    ILight l4 = createDynamicObject<ILight, DualLight>(11, DualLight(2.0));
    ILoud l5 = createDynamicObject<ILoud, DualLight>(13, DualLight(2.0));
    ILight l6 = createDynamicObject<ILight, AliasLight>(4, AliasLight(2.0));
    ILoud l7 = createDynamicObject<ILoud, ZeroLight>(0, ZeroLight(2.0));
    ILoud l8 = createDynamicObject<ILoud, ReuseLight>(11, ReuseLight(2.0));
    ILoud l9 = createDynamicObject<ILoud, AutoLight>(1, AutoLight(2.0));
    gOutputBuffer[0] = l0.intensity() + l1.intensity() + l2.intensity() + l3.volume() +
                       l4.intensity() + l5.volume() + l6.intensity() + l7.volume() +
                       l8.volume() + l9.volume();
    // CHECK: 141.0
}
