// slang-ir-glsl-legalize.cpp
#include "slang-ir-glsl-legalize.h"

#include "slang-ir-insert-debug-value-store.h"
#include "slang-ir-inst-pass-base.h"
#include "slang-ir-single-return.h"
#include "slang-ir-specialize-function-call.h"
#include "slang/emission/slang-extension-tracker.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

#include <functional>
#include <spirv/unified1/spirv.h>

namespace Slang
{
//
// Legalization of entry points for GLSL:
//

IRGlobalParam* addGlobalParam(IRModule* module, IRType* valueType)
{
    IRBuilder builder(module);

    return builder.createGlobalParam(valueType);
}

void moveValueBefore(IRInst* valueToMove, IRInst* placeBefore)
{
    valueToMove->removeFromParent();
    valueToMove->insertBefore(placeBefore);
}

// When scalarizing shader inputs/outputs for GLSL, we need a way
// to refer to a conceptual "value" that might comprise multiple
// IR-level values. We could in principle introduce tuple types
// into the IR so that everything stays at the IR level, but
// it seems easier to just layer it over the top for now.
//
// The `ScalarizedVal` type deals with the "tuple or single value?"
// question, and also the "l-value or r-value?" question.
struct ScalarizedValImpl : RefObject
{
};
struct ScalarizedTupleValImpl;
struct ScalarizedTypeAdapterValImpl;
struct ScalarizedArrayIndexValImpl;
struct FakeIndirectionValImpl;

struct ScalarizedVal
{
    enum class Flavor
    {
        // no value (null pointer)
        none,

        // A simple `IRInst*` that represents the actual value
        value,

        // An `IRInst*` that represents the address of the actual value
        address,

        // A `TupleValImpl` that represents zero or more `ScalarizedVal`s
        tuple,

        // A `TypeAdapterValImpl` that wraps a single `ScalarizedVal` and
        // represents an implicit type conversion applied to it on read
        // or write.
        typeAdapter,

        // Array index to the irValue. The actual index is stored in impl as
        // ScalarizedArrayIndexValImpl
        arrayIndex,

        // A `FakeIndirectionValImpl` that wraps another `ScalarizedVal`
        // and represents a conceptual address that points to that value.
        //
        fakeIndirection,
    };

    // Create a value representing a simple value
    static ScalarizedVal value(IRInst* irValue)
    {
        ScalarizedVal result;
        result.flavor = Flavor::value;
        result.irValue = irValue;
        return result;
    }

    // Create a value representing an address
    static ScalarizedVal address(IRInst* irValue)
    {
        ScalarizedVal result;
        result.flavor = Flavor::address;
        result.irValue = irValue;
        return result;
    }

    static ScalarizedVal tuple(ScalarizedTupleValImpl* impl)
    {
        ScalarizedVal result;
        result.flavor = Flavor::tuple;
        result.impl = (ScalarizedValImpl*)impl;
        return result;
    }

    static ScalarizedVal typeAdapter(ScalarizedTypeAdapterValImpl* impl)
    {
        ScalarizedVal result;
        result.flavor = Flavor::typeAdapter;
        result.impl = (ScalarizedValImpl*)impl;
        return result;
    }
    static ScalarizedVal scalarizedArrayIndex(ScalarizedArrayIndexValImpl* impl)
    {
        ScalarizedVal result;
        result.flavor = Flavor::arrayIndex;
        result.irValue = nullptr;
        result.impl = (ScalarizedValImpl*)impl;
        return result;
    }
    static ScalarizedVal fakeIndirection(FakeIndirectionValImpl* impl)
    {
        ScalarizedVal result;
        result.flavor = Flavor::fakeIndirection;
        result.irValue = nullptr;
        result.impl = (ScalarizedValImpl*)impl;
        return result;
    }

    List<IRInst*> leafAddresses();

    Flavor flavor = Flavor::none;
    IRInst* irValue = nullptr;
    RefPtr<ScalarizedValImpl> impl;
};

// This is the case for a value that is a "tuple" of other values
struct ScalarizedTupleValImpl : ScalarizedValImpl
{
    struct Element
    {
        IRStructKey* key;
        ScalarizedVal val;
    };

    IRType* type;
    List<Element> elements;

    // A tuple normally splits a struct: one element per field, with `key`
    // naming the field. An element-array tuple instead splits a user array
    // whose element type is an aggregate: one element per array index, in
    // index order, and every element's `key` is null — key-based lookup on
    // such a tuple is a contract violation (extractField asserts on it).
    // It is produced when GLSL legalization unrolls such an array into one
    // varying per element per field, so that every leaf varying can carry
    // its own Location. For these tuples, `type` is
    // `Array<elementFullType, elementCount>`, where `elementFullType` is
    // the full (enclosing-array-decorated) type each element val
    // represents, so consumers can peel exactly one array layer to select
    // an element. Elements are selected by array index, never by struct
    // key.
    bool isElementArray = false;

    // Set when the unrolled array sits inside an enclosing arrayed
    // dimension (a per-vertex or per-control-point dimension, recorded by
    // a non-null declarator at creation): the *declared* value's outermost
    // array dimension is that enclosing one, while this tuple's outermost
    // is the user array. The next generic subscript of the tuple therefore
    // addresses the enclosing dimension (a pass-through), and only after
    // one such subscript has consumed it does a subscript select a
    // user-array element. `materializeTupleValue` likewise assembles the
    // value enclosing-dimension-major to match the declared type.
    bool enclosingDimPending = false;

    // The enclosing dimension's element count, recorded at creation from
    // the declarator. For nested user arrays the enclosing count cannot be
    // re-derived from `type` (the element full type carries the inner user
    // dimensions outside the enclosing one), so it is stored here.
    // Meaningful only while `enclosingDimPending` is set.
    IRInst* enclosingDimCount = nullptr;
};

// This is the case for a value that is stored with one type,
// but needs to present itself as having a different type
struct ScalarizedTypeAdapterValImpl : ScalarizedValImpl
{
    ScalarizedVal val;
    IRType* actualType;  // the actual type of `val`
    IRType* pretendType; // the type this value pretends to have
};

struct ScalarizedArrayIndexValImpl : ScalarizedValImpl
{
    ScalarizedVal arrayVal;
    Index index;
    IRType* elementType;
};

struct FakeIndirectionValImpl : ScalarizedValImpl
{
    ScalarizedVal targetVal;
};

ScalarizedVal extractField(
    IRBuilder* builder,
    ScalarizedVal const& val,
    UInt fieldIndex, // Pass ~0 in to search for the index via the key
    IRStructKey* fieldKey);

ScalarizedVal extractField(IRBuilder* builder, ScalarizedVal const& val, IRStructKey* fieldKey)
{
    return extractField(builder, val, kMaxUInt, fieldKey);
}

ScalarizedVal adaptType(IRBuilder* builder, IRInst* val, IRType* toType, IRType* fromType);
ScalarizedVal adaptType(
    IRBuilder* builder,
    ScalarizedVal const& val,
    IRType* toType,
    IRType* fromType);
IRInst* materializeValue(IRBuilder* builder, ScalarizedVal const& val);
IRInst* materializeTupleValue(IRBuilder* builder, ScalarizedVal val);
ScalarizedVal getSubscriptVal(
    IRBuilder* builder,
    IRType* elementType,
    ScalarizedVal val,
    IRInst* indexVal);
ScalarizedVal getSubscriptVal(
    IRBuilder* builder,
    IRType* elementType,
    ScalarizedVal val,
    UInt index);
ScalarizedVal getPtrToVal(IRBuilder* builder, ScalarizedVal val);
ScalarizedVal dereferenceVal(IRBuilder* builder, ScalarizedVal val);

struct GlobalVaryingDeclarator
{
    enum class Flavor
    {
        array,
        meshOutputVertices,
        meshOutputIndices,
        meshOutputPrimitives,
    };

    Flavor flavor;
    IRInst* elementCount;
    GlobalVaryingDeclarator* next;
};

enum GLSLSystemValueKind
{
    General,
    PositionOutput,
    PositionInput,
    // The `FragDepth*` kinds are categorically different from `Position*`: their special
    // treatment decorates the fragment *entry point* (a conservative-depth execution mode),
    // not the `gl_FragDepth` global var. See the switch in
    // `createVarLayoutForLegalizedGlobalParam`.
    FragDepthGreater,
    FragDepthLess,
};

struct GLSLSystemValueInfo
{
    // The name of the built-in GLSL variable
    char const* name;

    // The name of an outer array that wraps
    // the variable, in the case of a GS input
    char const* outerArrayName;

    // The required type of the built-in variable
    IRType* requiredType;

    // If the built in GLSL variable is an array, holds the index into the array.
    // If < 0, then there is no array indexing
    Index arrayIndex;

    // The kind of the system value that requires special treatment.
    GLSLSystemValueKind kind = GLSLSystemValueKind::General;

    // The target builtin name.
    IRTargetBuiltinVarName targetVarName = IRTargetBuiltinVarName::Unknown;
};

static void leafAddressesImpl(List<IRInst*>& ret, const ScalarizedVal& v)
{
    switch (v.flavor)
    {
    case ScalarizedVal::Flavor::none:
    case ScalarizedVal::Flavor::value:
        break;

    case ScalarizedVal::Flavor::address:
        {
            ret.add(v.irValue);
        }
        break;
    case ScalarizedVal::Flavor::tuple:
        {
            auto tupleVal = as<ScalarizedTupleValImpl>(v.impl);
            for (auto e : tupleVal->elements)
            {
                leafAddressesImpl(ret, e.val);
            }
        }
        break;
    case ScalarizedVal::Flavor::typeAdapter:
        {
            auto typeAdapterVal = as<ScalarizedTypeAdapterValImpl>(v.impl);
            leafAddressesImpl(ret, typeAdapterVal->val);
        }
        break;
    }
}

List<IRInst*> ScalarizedVal::leafAddresses()
{
    List<IRInst*> ret;
    leafAddressesImpl(ret, *this);
    return ret;
}

static void addPatchDecorationToNonSystemValueLeaves(IRBuilder* builder, ScalarizedVal& value)
{
    for (auto leafAddr : value.leafAddresses())
    {
        auto leafLayout = findVarLayout(leafAddr);
        // Every leaf of a legalized varying has a layout attached in
        // `createVarLayoutForLegalizedGlobalParam`.
        SLANG_ASSERT(leafLayout);
        // System values are skipped: the SPIR-V emitter already adds Patch to the
        // gl_TessLevel* globals standing in for the SV_TessFactor/SV_InsideTessFactor
        // semantics, while others such as gl_TessCoord must not be patch at all.
        if (leafLayout->findAttr<IRSystemValueSemanticAttr>())
            continue;
        builder->addGLSLPatchDecoration(leafAddr);
    }
}

struct GLSLLegalizationContext
{
    Session* session;
    ShaderExtensionTracker* glslExtensionTracker;
    DiagnosticSink* sink;
    Stage stage;
    IRFunc* entryPointFunc;
    Dictionary<IRTargetBuiltinVarName, IRInst*> builtinVarMap;

    /// This dictionary stores all bindings of 'VaryingIn/VaryingOut'. We assume 'space' is 0.
    Dictionary<LayoutResourceKind, UIntSet> usedBindingIndex;

    GLSLLegalizationContext()
    {
        // Reserve for VaryingInput VaryingOutput
        usedBindingIndex.reserve(2);
    }

    struct SystemSemanticGlobal
    {
        void addIndex(Index index) { maxIndex = (index > maxIndex) ? index : maxIndex; }

        IRGlobalParam* globalParam;
        Count maxIndex;
    };

    // Currently only used for special cases of semantics which map to global variables
    Dictionary<UnownedStringSlice, SystemSemanticGlobal> systemNameToGlobalMap;

    // Map from a input parameter in fragment shader to its corresponding per-vertex array
    // to support the `GetAttributeAtVertex` intrinsic.
    Dictionary<IRInst*, IRInst*> mapVertexInputToPerVertexArray;

    void requireGLSLExtension(const UnownedStringSlice& name)
    {
        glslExtensionTracker->requireExtension(name);
    }

    void requireSPIRVVersion(const SemanticVersion& version)
    {
        glslExtensionTracker->requireSPIRVVersion(version);
    }

    void requireGLSLVersion(ProfileVersion version)
    {
        glslExtensionTracker->requireVersion(version);
    }

    Stage getStage() { return stage; }

    DiagnosticSink* getSink() { return sink; }

    IRBuilder* builder;
    IRBuilder* getBuilder() { return builder; }
};

// This examines the passed type and determines the GLSL mesh shader indices
// builtin name and type
GLSLSystemValueInfo* getMeshOutputIndicesSystemValueInfo(
    GLSLLegalizationContext* context,
    LayoutResourceKind kind,
    Stage stage,
    IRType* type,
    GlobalVaryingDeclarator* declarator,
    GLSLSystemValueInfo* inStorage)
{
    IRBuilder* builder = context->builder;
    if (stage != Stage::Mesh)
    {
        return nullptr;
    }
    if (kind != LayoutResourceKind::VaryingOutput)
    {
        return nullptr;
    }
    if (!declarator || declarator->flavor != GlobalVaryingDeclarator::Flavor::meshOutputIndices)
    {
        return nullptr;
    }

    inStorage->arrayIndex = -1;
    inStorage->outerArrayName = nullptr;

    // Points
    if (isIntegralType(type))
    {
        inStorage->name = "gl_PrimitivePointIndicesEXT";
        inStorage->requiredType = builder->getUIntType();
        return inStorage;
    }

    auto vectorCount = composeGetters<IRIntLit>(type, &IRVectorType::getElementCount);
    auto elemType = composeGetters<IRType>(type, &IRVectorType::getElementType);

    // Defence in depth: the front-end rejects invalid OutputIndices element
    // types, but serialized IR modules can bypass AST validation entirely.
    if (!vectorCount || !elemType)
        SLANG_UNEXPECTED("invalid OutputIndices element type reached GLSL legalization");

    // Lines
    if (vectorCount->getValue() == 2 && isIntegralType(elemType))
    {
        inStorage->name = "gl_PrimitiveLineIndicesEXT";
        inStorage->requiredType = builder->getVectorType(
            builder->getUIntType(),
            builder->getIntValue(builder->getIntType(), 2));
        return inStorage;
    }

    // Triangles
    if (vectorCount->getValue() == 3 && isIntegralType(elemType))
    {
        inStorage->name = "gl_PrimitiveTriangleIndicesEXT";
        inStorage->requiredType = builder->getVectorType(
            builder->getUIntType(),
            builder->getIntValue(builder->getIntType(), 3));
        return inStorage;
    }

    SLANG_UNREACHABLE("Unhandled mesh output indices type");
}

// Hold the in-stack linked list that represents the access chain
// to the current global varying parameter being created.
// e.g. if the user code has:
//    struct Params { in float member; }
//    void main(in Params inParams);
// Then the `outerParamInfo` when we get to `createSimpleGLSLVarying` for `member`
// will be:  {IRStructField member} -> {IRParam inParams} -> {IRFunc main}.
//
struct OuterParamInfoLink
{
    IRInst* outerParam;
    OuterParamInfoLink* next;
};

GLSLSystemValueInfo* getGLSLSystemValueInfo(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRVarLayout* varLayout,
    LayoutResourceKind kind,
    Stage stage,
    IRType* type,
    GlobalVaryingDeclarator* declarator,
    GLSLSystemValueInfo* inStorage,
    OuterParamInfoLink* outerParamInfo)
{
    SLANG_UNUSED(codeGenContext);

    if (auto indicesSemantic =
            getMeshOutputIndicesSystemValueInfo(context, kind, stage, type, declarator, inStorage))
    {
        return indicesSemantic;
    }

    char const* name = nullptr;
    char const* outerArrayName = nullptr;
    int arrayIndex = -1;
    GLSLSystemValueKind systemValueKind = GLSLSystemValueKind::General;
    IRTargetBuiltinVarName targetVarName = IRTargetBuiltinVarName::Unknown;
    auto semanticInst = varLayout->findSystemValueSemanticAttr();
    if (!semanticInst)
        return nullptr;

    String semanticNameSpelling = semanticInst->getName();
    auto semanticName = semanticNameSpelling.toLower();

    // HLSL semantic types can be found here
    // https://docs.microsoft.com/en-us/windows/desktop/direct3dhlsl/dx-graphics-hlsl-semantics
    /// NOTE! While there might be an "official" type for most of these in HLSL, in practice the
    /// user is allowed to declare almost anything that the HLSL compiler can implicitly convert
    /// to/from the correct type

    auto builder = context->getBuilder();
    IRType* requiredType = nullptr;

    if (semanticName == "sv_position")
    {
        // float4 in hlsl & glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_FragCoord.xhtml
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_Position.xhtml

        // This semantic can either work like `gl_FragCoord`
        // when it is used as a fragment shader input, or
        // like `gl_Position` when used in other stages.
        //
        // Note: This isn't as simple as testing input-vs-output,
        // because a user might have a VS output `SV_Position`,
        // and then pass it along to a GS that reads it as input.
        //
        if (stage == Stage::Fragment && kind == LayoutResourceKind::VaryingInput)
        {
            name = "gl_FragCoord";
            systemValueKind = GLSLSystemValueKind::PositionInput;
        }
        else if (stage == Stage::Geometry && kind == LayoutResourceKind::VaryingInput)
        {
            // As a GS input, the correct syntax is `gl_in[...].gl_Position`,
            // but that is not compatible with picking the array dimension later,
            // of course.
            outerArrayName = "gl_in";
            name = "gl_Position";
        }
        else
        {
            name = "gl_Position";
            if (kind == LayoutResourceKind::VaryingOutput)
            {
                systemValueKind = GLSLSystemValueKind::PositionOutput;
            }
        }

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 4));
    }
    else if (semanticName == "sv_target")
    {
        // Note: we do *not* need to generate some kind of `gl_`
        // builtin for fragment-shader outputs: they are just
        // ordinary `out` variables, with ordinary `location`s,
        // as far as GLSL is concerned.
        return nullptr;
    }
    else if (semanticName == "sv_clipdistance")
    {
        // TODO: type conversion is required here.

        // float in hlsl & glsl.
        // "Clip distance data. SV_ClipDistance values are each assumed to be a float32 signed
        // distance to a plane." In glsl clipping value meaning is probably different
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_ClipDistance.xhtml

        name = "gl_ClipDistance";
        requiredType = builder->getBasicType(BaseType::Float);

        arrayIndex = int(semanticInst->getIndex());
    }
    else if (semanticName == "sv_culldistance")
    {
        // float in hlsl & glsl.
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_CullDistance.xhtml

        context->requireGLSLExtension(UnownedStringSlice::fromLiteral("ARB_cull_distance"));

        // TODO: type conversion is required here.
        name = "gl_CullDistance";
        requiredType = builder->getBasicType(BaseType::Float);
    }
    else if (semanticName == "sv_coverage")
    {
        // uint in hlsl, int in glsl
        // https://www.opengl.org/sdk/docs/manglsl/docbook4/xhtml/gl_SampleMask.xml

        requiredType = builder->getBasicType(BaseType::Int);

        // Note: `gl_SampleMask` is actually an *array* of `int`,
        // rather than a single scalar. Because HLSL `SV_Coverage`
        // on allows for a 32 bits worth of coverage, we will
        // only use the first array element in the generated GLSL.

        if (kind == LayoutResourceKind::VaryingInput)
        {
            name = "gl_SampleMaskIn";
        }
        else
        {
            name = "gl_SampleMask";
        }
        arrayIndex = 0;
    }
    else if (semanticName == "sv_innercoverage")
    {
        // uint in hlsl, bool in glsl
        // https://www.khronos.org/registry/OpenGL/extensions/NV/NV_conservative_raster_underestimation.txt

        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_NV_conservative_raster_underestimation"));

        name = "gl_FragFullyCoveredNV";
        requiredType = builder->getBasicType(BaseType::Bool);
    }
    else if (semanticName == "sv_depth")
    {
        // Float in hlsl & glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_FragDepth.xhtml
        name = "gl_FragDepth";
        requiredType = builder->getBasicType(BaseType::Float);
    }
    else if (semanticName == "sv_depthgreaterequal")
    {
        // Same `gl_FragDepth` builtin as `SV_Depth`, but the depth value is constrained
        // to only ever increase. We record this via `FragDepthGreater` so the GLSL
        // emitter redeclares `layout(depth_greater) out float gl_FragDepth;` (glslang
        // maps that to the DepthGreater SPIR-V execution mode).

        // Type is 'unknown' in hlsl
        name = "gl_FragDepth";
        requiredType = builder->getBasicType(BaseType::Float);
        // The conservative-depth constraint applies to the depth *output* only. The
        // front-end already rejects a depth semantic used as input (E30702), so this
        // branch only legalizes the output varying; gating the kind on `VaryingOutput`
        // (as `sv_position` does for `PositionOutput`) makes that output-only intent
        // explicit and keeps the kind off any future non-output varying.
        if (kind == LayoutResourceKind::VaryingOutput)
            systemValueKind = GLSLSystemValueKind::FragDepthGreater;
    }
    else if (semanticName == "sv_depthlessequal")
    {
        // Same `gl_FragDepth` builtin as `SV_Depth`, but constrained to only ever
        // decrease; recorded via `FragDepthLess` so the GLSL emitter redeclares
        // `layout(depth_less) out float gl_FragDepth;` (DepthLess execution mode).

        // 'unknown' in hlsl, float in glsl
        name = "gl_FragDepth";
        requiredType = builder->getBasicType(BaseType::Float);
        // Output-only, gated as in the `sv_depthgreaterequal` branch above.
        if (kind == LayoutResourceKind::VaryingOutput)
            systemValueKind = GLSLSystemValueKind::FragDepthLess;
    }
    else if (semanticName == "sv_dispatchthreadid")
    {
        // uint3 in hlsl, uvec3 in glsl
        // https://www.opengl.org/sdk/docs/manglsl/docbook4/xhtml/gl_GlobalInvocationID.xml
        name = "gl_GlobalInvocationID";

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::UInt),
            builder->getIntValue(builder->getIntType(), 3));
    }
    else if (semanticName == "sv_domainlocation")
    {
        // float2|3 in hlsl, vec3 in glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_TessCoord.xhtml

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 3));

        name = "gl_TessCoord";
    }
    else if (semanticName == "sv_groupid")
    {
        // uint3 in hlsl, uvec3 in glsl
        // https://www.opengl.org/sdk/docs/manglsl/docbook4/xhtml/gl_WorkGroupID.xml
        name = "gl_WorkGroupID";

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::UInt),
            builder->getIntValue(builder->getIntType(), 3));
    }
    else if (semanticName == "sv_groupindex")
    {
        // uint in hlsl & in glsl
        name = "gl_LocalInvocationIndex";
        requiredType = builder->getBasicType(BaseType::UInt);
    }
    else if (semanticName == "sv_groupthreadid")
    {
        // uint3 in hlsl, uvec3 in glsl
        name = "gl_LocalInvocationID";

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::UInt),
            builder->getIntValue(builder->getIntType(), 3));
    }
    else if (semanticName == "sv_gsinstanceid")
    {
        // uint in hlsl, int in glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_InvocationID.xhtml

        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_InvocationID";
    }
    else if (semanticName == "sv_instanceid")
    {
        // https://docs.microsoft.com/en-us/windows/desktop/direct3d11/d3d10-graphics-programming-guide-input-assembler-stage-using#instanceid
        // uint in hlsl, int in glsl

        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_InstanceIndex";
        targetVarName = IRTargetBuiltinVarName::HlslInstanceID;
        context->requireSPIRVVersion(SemanticVersion(1, 3));
        context->requireGLSLVersion(ProfileVersion::GLSL_460);
        context->requireGLSLExtension(toSlice("GL_ARB_shader_draw_parameters"));
    }
    else if (semanticName == "sv_vulkaninstanceid")
    {
        // https://docs.microsoft.com/en-us/windows/desktop/direct3d11/d3d10-graphics-programming-guide-input-assembler-stage-using#instanceid
        // uint in hlsl, int in glsl
        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_InstanceIndex";
    }
    else if (semanticName == "sv_isfrontface")
    {
        // bool in hlsl & glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_FrontFacing.xhtml
        name = "gl_FrontFacing";
        requiredType = builder->getBasicType(BaseType::Bool);
    }
    else if (semanticName == "sv_outputcontrolpointid")
    {
        // uint in hlsl, int in glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_InvocationID.xhtml

        name = "gl_InvocationID";

        requiredType = builder->getBasicType(BaseType::Int);
    }
    else if (semanticName == "sv_pointsize")
    {
        // float in hlsl & glsl
        name = "gl_PointSize";
        requiredType = builder->getBasicType(BaseType::Float);
    }
    else if (semanticName == "sv_pointcoord")
    {
        name = "gl_PointCoord";
        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 2));
    }
    else if (semanticName == "sv_drawindex")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_460);
        context->requireGLSLExtension(toSlice("GL_ARB_shader_draw_parameters"));

        name = "gl_DrawID";
        requiredType = builder->getBasicType(BaseType::Int);
    }
    else if (semanticName == "sv_deviceindex")
    {
        name = "gl_DeviceIndex";
        requiredType = builder->getBasicType(BaseType::Int);
        context->requireGLSLExtension(UnownedStringSlice::fromLiteral("GL_EXT_device_group"));
    }
    else if (semanticName == "sv_primitiveid")
    {
        // uint in hlsl, int in glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_PrimitiveID.xhtml
        requiredType = builder->getBasicType(BaseType::Int);

        switch (context->getStage())
        {
        default:
            name = "gl_PrimitiveID";
            break;

        case Stage::Geometry:
            // GLSL makes a confusing design choice here.
            //
            // All the non-GS stages use `gl_PrimitiveID` to access
            // the *input* primitive ID, but a GS uses `gl_PrimitiveID`
            // to acces an *output* primitive ID (that will be passed
            // along to the fragment shader).
            //
            // For a GS to get an input primitive ID (the thing that
            // other stages access with `gl_PrimitiveID`), the
            // programmer must write `gl_PrimitiveIDIn`.
            //
            if (kind == LayoutResourceKind::VaryingInput)
            {
                name = "gl_PrimitiveIDIn";
            }
            else
            {
                name = "gl_PrimitiveID";
            }
            break;
        }
    }
    else if (semanticName == "sv_rendertargetarrayindex")
    {
        // uint on hlsl, int on glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_Layer.xhtml

        switch (context->getStage())
        {
        case Stage::Geometry:
            context->requireGLSLVersion(ProfileVersion::GLSL_150);
            break;

        case Stage::Fragment:
            context->requireGLSLVersion(ProfileVersion::GLSL_430);
            break;

        default:
            context->requireGLSLVersion(ProfileVersion::GLSL_450);
            context->requireSPIRVVersion(SemanticVersion(1, 5, 0));
            context->requireGLSLExtension(
                UnownedStringSlice::fromLiteral("GL_ARB_shader_viewport_layer_array"));
            break;
        }

        name = "gl_Layer";
        requiredType = builder->getBasicType(BaseType::Int);
    }
    else if (semanticName == "sv_sampleindex")
    {
        // uint in hlsl, int in glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_SampleID.xhtml

        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_SampleID";
    }
    else if (semanticName == "sv_vulkansampleposition")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_400);
        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 2));
        name = "gl_SamplePosition";
    }
    else if (semanticName == "sv_stencilref")
    {
        // uint in hlsl, int in glsl
        // https://www.khronos.org/registry/OpenGL/extensions/ARB/ARB_shader_stencil_export.txt

        requiredType = builder->getBasicType(BaseType::Int);

        context->requireGLSLExtension(UnownedStringSlice::fromLiteral("ARB_shader_stencil_export"));
        name = "gl_FragStencilRef";
    }
    else if (semanticName == "sv_tessfactor")
    {
        // TODO(JS): Adjust type does *not* handle the conversion correctly. More specifically a
        // float array hlsl parameter goes through code to make SOA in createGLSLGlobalVaryingsImpl.
        //
        // Can be input and output.
        //
        // https://docs.microsoft.com/en-us/windows/desktop/direct3dhlsl/sv-tessfactor
        // "Tessellation factors must be declared as an array; they cannot be packed into a single
        // vector."
        //
        // float[2|3|4] in hlsl, float[4] on glsl (ie both are arrays but might be different size)
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_TessLevelOuter.xhtml

        name = "gl_TessLevelOuter";

        // float[4] on glsl
        requiredType = builder->getArrayType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 4));
    }
    else if (semanticName == "sv_insidetessfactor")
    {
        name = "gl_TessLevelInner";

        // float[2] on glsl
        requiredType = builder->getArrayType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 2));
    }
    else if (semanticName == "sv_vertexid")
    {
        // uint in hlsl, int in glsl (https://www.khronos.org/opengl/wiki/Built-in_Variable_(GLSL))
        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_VertexIndex";
        targetVarName = IRTargetBuiltinVarName::HlslVertexID;
        context->requireSPIRVVersion(SemanticVersion(1, 3));
        context->requireGLSLVersion(ProfileVersion::GLSL_460);
        context->requireGLSLExtension(toSlice("GL_ARB_shader_draw_parameters"));
    }
    else if (semanticName == "sv_vulkanvertexid")
    {
        // uint in hlsl, int in glsl (https://www.khronos.org/opengl/wiki/Built-in_Variable_(GLSL))
        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_VertexIndex";
    }
    else if (semanticName == "sv_viewid")
    {
        // uint in hlsl, int in glsl
        // https://github.com/KhronosGroup/GLSL/blob/master/extensions/ext/GL_EXT_multiview.txt
        requiredType = builder->getBasicType(BaseType::Int);
        context->requireGLSLExtension(UnownedStringSlice::fromLiteral("GL_EXT_multiview"));
        name = "gl_ViewIndex";
    }
    else if (semanticName == "sv_viewportarrayindex")
    {
        // uint on hlsl, int on glsl
        // https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/gl_ViewportIndex.xhtml

        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_ViewportIndex";
    }
    else if (semanticName == "nv_x_right")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_450);
        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_NVX_multiview_per_view_attributes"));

        // The actual output in GLSL is:
        //
        //    vec4 gl_PositionPerViewNV[];
        //
        // and is meant to support an arbitrary number of views,
        // while the HLSL case just defines a second position
        // output.
        //
        // For now we will hack this by:
        //   1. Mapping an `NV_X_Right` output to `gl_PositionPerViewNV[1]`
        //      (that is, just one element of the output array)
        //   2. Adding logic to copy the traditional `gl_Position` output
        //      over to `gl_PositionPerViewNV[0]`
        //

        name = "gl_PositionPerViewNV[1]";
        arrayIndex = 1;

        //            shared->requiresCopyGLPositionToPositionPerView = true;
    }
    else if (semanticName == "nv_viewport_mask")
    {
        // TODO: This doesn't seem to work correctly on it's own between hlsl/glsl

        // Indeed on slang issue 109 claims this remains a problem
        // https://github.com/shader-slang/slang/issues/109

        // On hlsl it's UINT related. "higher 16 bits for the right view, lower 16 bits for the left
        // view." There is use in hlsl shader code as uint4 - not clear if that varies
        // https://github.com/KhronosGroup/GLSL/blob/master/extensions/nvx/GL_NVX_multiview_per_view_attributes.txt
        // On glsl its highp int gl_ViewportMaskPerViewNV[];

        context->requireGLSLVersion(ProfileVersion::GLSL_450);
        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_NVX_multiview_per_view_attributes"));

        name = "gl_ViewportMaskPerViewNV";
        //            globalVarExpr = createGLSLBuiltinRef("gl_ViewportMaskPerViewNV",
        //                getUnsizedArrayType(getIntType()));
    }
    else if (semanticName == "sv_barycentrics")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_450);
        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_EXT_fragment_shader_barycentric"));

        name = "gl_BaryCoordEXT";

        // We select the no-perspective builtin when any declaration in the chain, from the
        // field out to the entry-point parameter, is `noperspective`. Direct SPIR-V makes this
        // choice again in `maybeEmitSystemVal`, from the decorations that
        // `createVarLayoutForLegalizedGlobalParam` copies off the innermost declaration with
        // any, so the two disagree when `noperspective` is only on an enclosing declaration.
        for (auto paramInfo = outerParamInfo; paramInfo; paramInfo = paramInfo->next)
        {
            auto outerParam = paramInfo->outerParam;
            auto decorParent = outerParam;
            if (auto field = as<IRStructField>(decorParent))
                decorParent = field->getKey();
            if (!hasInterpolationMode(decorParent, IRInterpolationMode::NoPerspective))
                continue;
            name = "gl_BaryCoordNoPerspEXT";
            break;
        }

        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Float),
            builder->getIntValue(builder->getIntType(), 3));
    }
    else if (semanticName == "sv_cullprimitive")
    {
        name = "gl_CullPrimitiveEXT";
    }
    else if (semanticName == "sv_shadingrate")
    {
        if (kind == LayoutResourceKind::VaryingInput)
        {
            name = "gl_ShadingRateEXT";
        }
        else
        {
            name = "gl_PrimitiveShadingRateEXT";
        }
    }
    else if (semanticName == "sv_fragsize")
    {
        name = "gl_FragSizeEXT";
        context->requireGLSLVersion(ProfileVersion::GLSL_450);
        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_EXT_fragment_invocation_density"));
        requiredType = builder->getVectorType(
            builder->getBasicType(BaseType::Int),
            builder->getIntValue(builder->getIntType(), 2));
    }
    else if (semanticName == "sv_fraginvocationcount")
    {
        name = "gl_FragInvocationCountEXT";
        context->requireGLSLVersion(ProfileVersion::GLSL_450);
        context->requireGLSLExtension(
            UnownedStringSlice::fromLiteral("GL_EXT_fragment_invocation_density"));
        requiredType = builder->getIntType();
    }
    else if (semanticName == "sv_startvertexlocation")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_460);

        // uint in hlsl, int in glsl (https://www.khronos.org/opengl/wiki/Built-in_Variable_(GLSL))
        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_BaseVertex";
    }
    else if (semanticName == "sv_startinstancelocation")
    {
        context->requireGLSLVersion(ProfileVersion::GLSL_460);

        // uint in hlsl, int in glsl (https://www.khronos.org/opengl/wiki/Built-in_Variable_(GLSL))
        requiredType = builder->getBasicType(BaseType::Int);
        name = "gl_BaseInstance";
    }

    inStorage->targetVarName = targetVarName;
    if (name)
    {
        inStorage->name = name;
        inStorage->outerArrayName = outerArrayName;
        inStorage->requiredType = requiredType;
        inStorage->arrayIndex = arrayIndex;
        inStorage->kind = systemValueKind;
        return inStorage;
    }

    context->getSink()->diagnose(Diagnostics::UnknownSystemValueSemantic{
        .semanticName = semanticNameSpelling,
        .location = varLayout->sourceLoc,
    });
    return nullptr;
}

void createVarLayoutForLegalizedGlobalParam(
    GLSLLegalizationContext* context,
    IRInst* globalParam,
    IRBuilder* builder,
    IRVarLayout* inVarLayout,
    IRTypeLayout* typeLayout,
    LayoutResourceKind kind,
    UInt bindingIndex,
    UInt bindingSpace,
    GlobalVaryingDeclarator* declarator,
    OuterParamInfoLink* outerParamInfo,
    GLSLSystemValueInfo* systemValueInfo)
{
    context->usedBindingIndex[kind].add(bindingIndex);

    // We need to construct a fresh layout for the variable, even
    // if the original had its own layout, because it might be
    // an `inout` parameter, and we only want to deal with the case
    // described by our `kind` parameter.
    //
    IRVarLayout::Builder varLayoutBuilder(builder, typeLayout);
    varLayoutBuilder.cloneEverythingButOffsetsFrom(inVarLayout);
    auto varOffsetInfo = varLayoutBuilder.findOrAddResourceInfo(kind);
    varOffsetInfo->offset = bindingIndex;
    varOffsetInfo->space = bindingSpace;
    IRVarLayout* varLayout = varLayoutBuilder.build();
    builder->addLayoutDecoration(globalParam, varLayout);

    // Use the innermost interpolation mode, but scan the entire declaration
    // chain for precise. A field may specify nointerpolation while its enclosing
    // output parameter specifies precise; both qualifiers apply to the field.
    bool foundInterpolationMode = false;
    for (; outerParamInfo; outerParamInfo = outerParamInfo->next)
    {
        auto paramInfo = outerParamInfo->outerParam;
        auto decorParent = paramInfo;
        if (auto field = as<IRStructField>(decorParent))
            decorParent = field->getKey();
        // A precise output field or parameter remains precise after scalarization.
        // Keep that qualifier on the resulting output address so the SPIR-V backend
        // can trace the values stored into it after the original declaration is gone.
        if (kind == LayoutResourceKind::VaryingOutput &&
            decorParent->findDecoration<IRPreciseDecoration>() &&
            !globalParam->findDecoration<IRPreciseDecoration>())
        {
            builder->addSimpleDecoration<IRPreciseDecoration>(globalParam);
        }
        if (!foundInterpolationMode)
        {
            // Copy every interpolation decoration of the innermost declaration that has any:
            // an interpolation mode and a sampling location combine (`noperspective centroid`).
            for (auto decor : decorParent->getDecorations())
            {
                if (auto interpolationModeDecor = as<IRInterpolationModeDecoration>(decor))
                {
                    builder->addInterpolationModeDecoration(
                        globalParam,
                        interpolationModeDecor->getMode());
                    foundInterpolationMode = true;
                }
            }
        }
    }

    if (declarator && declarator->flavor == GlobalVaryingDeclarator::Flavor::meshOutputPrimitives)
    {
        builder->addDecoration(globalParam, kIROp_GLSLPrimitivesRateDecoration);
    }

    if (systemValueInfo)
    {
        builder->addImportDecoration(
            globalParam,
            UnownedTerminatedStringSlice(systemValueInfo->name));

        if (auto outerArrayName = systemValueInfo->outerArrayName)
        {
            builder->addGLSLOuterArrayDecoration(
                globalParam,
                UnownedTerminatedStringSlice(outerArrayName));
        }

        switch (systemValueInfo->kind)
        {
        case GLSLSystemValueKind::PositionOutput:
            builder->addGLPositionOutputDecoration(globalParam);
            break;
        case GLSLSystemValueKind::PositionInput:
            builder->addGLPositionInputDecoration(globalParam);
            break;
        case GLSLSystemValueKind::FragDepthGreater:
            // The depth-test condition is an execution-mode property of the fragment
            // entry point (like `early_fragment_tests`), so we mark the entry point
            // rather than the `gl_FragDepth` builtin var. Unlike the other cases here,
            // this decorates the entry point, not `globalParam`. The decoration is
            // idempotent by construction: the depth output is unique per entry point, the
            // front-end rejects depth-as-input (E30702), and these ops are in
            // `isSimpleDecoration` so `addDecoration` deduplicates a repeat attach
            // (mirroring the `early_fragment_tests` precedent) — at most one qualifier
            // reaches emit. The decoration is consumed only by the GLSL emitter; this
            // legalization pass also runs for the direct-SPIR-V path, where the decoration
            // is inert (the SPIR-V emitter derives the mode independently).
            builder->addDecoration(context->entryPointFunc, kIROp_GLSLFragDepthGreaterDecoration);
            break;
        case GLSLSystemValueKind::FragDepthLess:
            builder->addDecoration(context->entryPointFunc, kIROp_GLSLFragDepthLessDecoration);
            break;
        default:
            break;
        }

        if (systemValueInfo->targetVarName != IRTargetBuiltinVarName::Unknown)
        {
            builder->addTargetBuiltinVarDecoration(globalParam, systemValueInfo->targetVarName);
            context->builtinVarMap[systemValueInfo->targetVarName] = globalParam;
        }
    }
}

IRInst* getOrCreateBuiltinParamForHullShader(
    GLSLLegalizationContext* context,
    UnownedStringSlice builtinSemantic)
{
    IRInst* outputControlPointIdParam = nullptr;
    if (context->stage == Stage::Hull)
    {
        for (auto param : context->entryPointFunc->getParams())
        {
            auto layout = findVarLayout(param);
            if (!layout)
                continue;
            auto sysAttr = layout->findSystemValueSemanticAttr();
            if (!sysAttr)
                continue;
            if (sysAttr->getName().caseInsensitiveEquals(builtinSemantic))
            {
                outputControlPointIdParam = param;
                if (as<IRPtrTypeBase>(outputControlPointIdParam->getDataType()))
                {
                    IRBuilder builder(param);
                    setInsertAfterOrdinaryInst(&builder, param);
                    outputControlPointIdParam = builder.emitLoad(param);
                }
                break;
            }
        }
        if (!outputControlPointIdParam)
        {
            IRBuilder builder(context->entryPointFunc);
            auto paramType = builder.getIntType();
            builder.setInsertBefore(
                context->entryPointFunc->getFirstBlock()->getFirstOrdinaryInst());
            outputControlPointIdParam = builder.emitParam(paramType);
            IRStructTypeLayout::Builder typeBuilder(&builder);
            auto typeLayout = typeBuilder.build();
            IRVarLayout::Builder varLayoutBuilder(&builder, typeLayout);
            varLayoutBuilder.setSystemValueSemantic(builtinSemantic, 0);
            varLayoutBuilder.findOrAddResourceInfo(LayoutResourceKind::VaryingInput);
            auto varLayout = varLayoutBuilder.build();
            builder.addLayoutDecoration(outputControlPointIdParam, varLayout);
        }
    }
    return outputControlPointIdParam;
}

/// Builds the `IRTypeLayout` for a patch constant function's result type.
///
/// Field offsets are relative to the enclosing struct, not absolute locations, and no locations
/// are reserved here. The caller (`invokePatchConstantFuncInHullShader`) captures the first free
/// slot before calling, stores it as the result offset, and reserves `[base, base + span)` from
/// the layout's `VaryingOutput` size afterwards.
///
/// TODO: there is a more general issue with nested arrayed structs in (#13330);
/// take this case into account when fixing it as well.
IRTypeLayout* createPatchConstantFuncResultTypeLayout(
    CodeGenContext* codeGenContext,
    IRBuilder& irBuilder,
    IRType* type)
{
    if (auto structType = as<IRStructType>(type))
    {
        UInt reservedCount = 0;
        IRStructTypeLayout::Builder builder(&irBuilder);
        for (auto field : structType->getFields())
        {
            auto fieldType = field->getFieldType();
            IRTypeLayout* fieldTypeLayout =
                createPatchConstantFuncResultTypeLayout(codeGenContext, irBuilder, fieldType);
            IRVarLayout::Builder fieldVarLayoutBuilder(&irBuilder, fieldTypeLayout);
            auto decoration = field->getKey()->findDecoration<IRSemanticDecoration>();
            if (decoration &&
                decoration->getSemanticName().startsWithCaseInsensitive(toSlice("sv_")))
            {
                fieldVarLayoutBuilder.setSystemValueSemantic(decoration->getSemanticName(), 0);
            }
            else
            {
                // A field with a user semantic (non-sv_) or no semantic is an ordinary varying
                // output: give it a real location instead of leaving it at the default (location
                // 0), which would collide with per-control-point outputs (see #12726).
                auto varLayoutForKind =
                    fieldVarLayoutBuilder.findOrAddResourceInfo(LayoutResourceKind::VaryingOutput);

                UInt space = 0;
                varLayoutForKind->space = space;

                IRTypeSizeAttr* sizeAttr =
                    fieldTypeLayout->findSizeAttr(LayoutResourceKind::VaryingOutput);
                UInt varyingCount = sizeAttr ? sizeAttr->getFiniteSize() : 0;

                varLayoutForKind->offset = reservedCount;
                reservedCount += varyingCount;
            }
            builder.addField(field->getKey(), fieldVarLayoutBuilder.build());
        }
        if (reservedCount != 0)
        {
            builder.addResourceUsage(
                LayoutResourceKind::VaryingOutput,
                LayoutSize::fromRaw(reservedCount));
        }
        auto typeLayout = builder.build();
        return typeLayout;
    }
    else if (auto arrayType = as<IRArrayTypeBase>(type))
    {
        auto elementTypeLayout = createPatchConstantFuncResultTypeLayout(
            codeGenContext,
            irBuilder,
            arrayType->getElementType());
        IRArrayTypeLayout::Builder builder(&irBuilder, elementTypeLayout);
        if (auto sizeAttr = elementTypeLayout->findSizeAttr(LayoutResourceKind::VaryingOutput))
        {
            auto elementCount = as<IRIntLit>(arrayType->getElementCount());
            SLANG_RELEASE_ASSERT(elementCount && "patch constant array size must be fixed.");
            builder.addResourceUsage(
                LayoutResourceKind::VaryingOutput,
                sizeAttr->getSize() * elementCount->getValue());
        }
        return builder.build();
    }
    else if (auto matrixType = as<IRMatrixType>(type))
    {
        // A matrix patch output must reserve the same location count the
        // domain-side varying input layout gives it (the storage-major axis,
        // see `getSimpleVaryingParameterTypeLayout`).
        auto rowCount = as<IRIntLit>(matrixType->getRowCount());
        auto columnCount = as<IRIntLit>(matrixType->getColumnCount());
        SLANG_RELEASE_ASSERT(
            rowCount && columnCount && "patch constant matrix dimensions must be fixed.");
        size_t locationCount = 0;
        size_t unusedMinorCount = 0;
        getMatrixLayoutAxisCounts(
            (size_t)rowCount->getValue(),
            (size_t)columnCount->getValue(),
            codeGenContext->getTargetReq()->getOptionSet().getMatrixLayoutMode(),
            locationCount,
            unusedMinorCount);
        IRTypeLayout::Builder builder(&irBuilder);
        builder.addResourceUsage(
            LayoutResourceKind::VaryingOutput,
            LayoutSize::fromRaw(locationCount));
        return builder.build();
    }
    else
    {
        IRTypeLayout::Builder builder(&irBuilder);
        builder.addResourceUsage(LayoutResourceKind::VaryingOutput, LayoutSize::fromRaw(1));
        return builder.build();
    }
}

ScalarizedVal legalizeEntryPointReturnValueForGLSL(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRBuilder& builder,
    IRFunc* func,
    IRVarLayout* resultLayout);

void invokePatchConstantFuncInHullShader(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    ScalarizedVal outputPatchVal)
{
    auto entryPoint = context->entryPointFunc;
    auto patchConstantFuncDecor = entryPoint->findDecoration<IRPatchConstantFuncDecoration>();
    if (!patchConstantFuncDecor)
        return;
    IRInst* inputPatchArg = nullptr;
    for (auto param : entryPoint->getParams())
    {
        if (as<IRHLSLInputPatchType>(param->getDataType()))
        {
            inputPatchArg = param;
            break;
        }
    }
    IRBuilder builder(entryPoint);
    builder.setInsertInto(entryPoint);
    IRBlock* conditionBlock = builder.emitBlock();
    for (auto block : entryPoint->getBlocks())
    {
        if (auto returnInst = as<IRReturn>(block->getTerminator()))
        {
            builder.setInsertBefore(returnInst);
            builder.emitBranch(conditionBlock);
            returnInst->removeAndDeallocate();
        }
    }
    builder.setInsertInto(conditionBlock);
    builder.emitIntrinsicInst(builder.getVoidType(), kIROp_ControlBarrier, 0, nullptr);
    auto index = getOrCreateBuiltinParamForHullShader(context, toSlice("SV_OutputControlPointID"));
    auto condition = builder.emitEql(index, builder.getIntValue(builder.getIntType(), 0));
    auto outputPatchArg = materializeValue(&builder, outputPatchVal);

    List<IRInst*> args;
    auto constantFunc = as<IRFunc>(patchConstantFuncDecor->getFunc());
    for (auto param : constantFunc->getParams())
    {
        if (as<IRHLSLOutputPatchType>(param->getDataType()))
        {
            if (!outputPatchArg)
            {
                context->getSink()->diagnose(Diagnostics::UnknownPatchConstantParameter{
                    .param = param,
                    .location = param->sourceLoc});
                return;
            }
            param->setFullType(outputPatchArg->getDataType());
            args.add(outputPatchArg);
        }
        else if (auto inputPatchType = as<IRHLSLInputPatchType>(param->getDataType()))
        {
            if (!inputPatchArg)
            {
                context->getSink()->diagnose(Diagnostics::UnknownPatchConstantParameter{
                    .param = param,
                    .location = param->sourceLoc});
                return;
            }
            auto arrayType = builder.getArrayType(
                inputPatchType->getElementType(),
                inputPatchType->getElementCount());
            param->setFullType(arrayType);
            args.add(inputPatchArg);
        }
        else
        {
            auto layout = findVarLayout(param);
            if (!layout)
            {
                context->getSink()->diagnose(Diagnostics::UnknownPatchConstantParameter{
                    .param = param,
                    .location = param->sourceLoc});
                return;
            }
            auto sysAttr = layout->findSystemValueSemanticAttr();
            if (!sysAttr)
            {
                context->getSink()->diagnose(Diagnostics::UnknownPatchConstantParameter{
                    .param = param,
                    .location = param->sourceLoc});
                return;
            }
            if (sysAttr->getName().caseInsensitiveEquals(toSlice("SV_OutputControlPointID")))
            {
                args.add(getOrCreateBuiltinParamForHullShader(
                    context,
                    toSlice("SV_OutputControlPointID")));
            }
            else if (sysAttr->getName().caseInsensitiveEquals(toSlice("SV_PrimitiveID")))
            {
                args.add(getOrCreateBuiltinParamForHullShader(context, toSlice("SV_PrimitiveID")));
            }
            else
            {
                context->getSink()->diagnose(Diagnostics::UnknownPatchConstantParameter{
                    .param = param,
                    .location = param->sourceLoc});
                return;
            }
        }
    }

    IRBlock* trueBlock;
    IRBlock* mergeBlock;
    builder.emitIfWithBlocks(condition, trueBlock, mergeBlock);
    builder.setInsertInto(trueBlock);
    builder.emitCallInst(builder.getVoidType(), constantFunc, args.getArrayView());
    builder.emitBranch(mergeBlock);
    builder.setInsertInto(mergeBlock);
    builder.emitReturn();
    fixUpFuncType(entryPoint, builder.getVoidType());

    if (auto readNoneDecor = constantFunc->findDecoration<IRReadNoneDecoration>())
        readNoneDecor->removeAndDeallocate();
    if (auto noSideEffectDecor = constantFunc->findDecoration<IRNoSideEffectDecoration>())
        noSideEffectDecor->removeAndDeallocate();

    builder.setInsertBefore(constantFunc->getFirstBlock()->getFirstOrdinaryInst());

    auto constantOutputType = constantFunc->getResultType();
    // Struct field offsets are relative to this base (see createPatchConstantFuncResultTypeLayout).
    auto constantOutputBase =
        context->usedBindingIndex[LayoutResourceKind::VaryingOutput].getLSBZero();
    IRTypeLayout* constantOutputLayout =
        createPatchConstantFuncResultTypeLayout(codeGenContext, builder, constantOutputType);
    IRVarLayout::Builder resultVarLayoutBuilder(&builder, constantOutputLayout);
    if (auto semanticDecor = constantFunc->findDecoration<IRSemanticDecoration>())
        resultVarLayoutBuilder.setSystemValueSemantic(semanticDecor->getSemanticName(), 0);
    if (auto sizeAttr = constantOutputLayout->findSizeAttr(LayoutResourceKind::VaryingOutput))
    {
        auto resultVarInfo =
            resultVarLayoutBuilder.findOrAddResourceInfo(LayoutResourceKind::VaryingOutput);
        resultVarInfo->offset = (UInt)constantOutputBase;
        resultVarInfo->space = 0;
        for (UInt i = 0; i < sizeAttr->getFiniteSize(); ++i)
        {
            context->usedBindingIndex[LayoutResourceKind::VaryingOutput].add(
                constantOutputBase + (Index)i);
        }
    }

    context->entryPointFunc = constantFunc;
    context->stage = Stage::Unknown;
    auto patchConstantFuncOutputVal = legalizeEntryPointReturnValueForGLSL(
        context,
        codeGenContext,
        builder,
        constantFunc,
        resultVarLayoutBuilder.build());
    context->entryPointFunc = entryPoint;
    context->stage = Stage::Hull;

    addPatchDecorationToNonSystemValueLeaves(&builder, patchConstantFuncOutputVal);

    fixUpFuncType(constantFunc);
}

static bool targetBuiltinRequiresLegalization(IRTargetBuiltinVarName builtinVarName)
{
    return (builtinVarName == IRTargetBuiltinVarName::HlslInstanceID) ||
           (builtinVarName == IRTargetBuiltinVarName::HlslVertexID);
}

/// Wrap `type` using the information encoded in the given `declarator`.
///
/// If `declarator` is null, returns `type` as-is.
/// If `declarator` is an array declarator, returns an array of `type`,
/// taking its element count from `declarator`.
/// Other cases of declarator are handled similarly.
///
IRType* wrapTypeUsingDeclarators(
    IRBuilder* builder,
    IRType* type,
    GlobalVaryingDeclarator* declarator)
{
    if (!declarator)
        return type;

    auto inner = wrapTypeUsingDeclarators(builder, type, declarator->next);

    switch (declarator->flavor)
    {
    default:
        SLANG_UNEXPECTED("unhandled case of declarator");
        break;

    case GlobalVaryingDeclarator::Flavor::array:
    case GlobalVaryingDeclarator::Flavor::meshOutputVertices:
    case GlobalVaryingDeclarator::Flavor::meshOutputPrimitives:
    case GlobalVaryingDeclarator::Flavor::meshOutputIndices:
        {
            return builder->getArrayType(inner, declarator->elementCount);
        }
    }
}

ScalarizedVal createSimpleGLSLGlobalVarying(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRBuilder* builder,
    IRType* leafUserDeclaredParamType,
    IRVarLayout* userDeclaredParamVarLayout,
    IRTypeLayout* leafUserDeclaredParamTypeLayout,
    LayoutResourceKind kind,
    Stage stage,
    UInt bindingIndex,
    UInt bindingSpace,
    GlobalVaryingDeclarator* declarator,
    OuterParamInfoLink* outerParamInfo,
    StringBuilder& nameHintSB)
{
    // Note: The `leafUserDeclaredType` represents the type
    // that was arrived at by recursively decomposing things
    // like arrays and `struct` types. Any surrounding arrays
    // (or array-like types such as mesh shader outputs) will
    // be gathered up into the `declarator` that is passed down,
    // so that we can reconstruct an SOA-ified version of the
    // original parameter, for each leaf field/value.

    // We start by checking if the context of this leaf field/value
    // tells us that it should use a system-value semantic.
    //
    // Such a semantic should come from the `userDeclaredParamVarLayout` that was
    // passed in, although that layout might have been applied to
    // a parameter or field that does not exactly match the
    // `leafUserDeclaredType` that this function has received, because
    // the semantic might have been applied to, e.g., a parameter
    // of array type, such that the array would have been unwrapped
    // (and turned into an entry in the `declarator`).
    //
    GLSLSystemValueInfo systemValueInfoStorage;
    auto systemValueInfo = getGLSLSystemValueInfo(
        context,
        codeGenContext,
        userDeclaredParamVarLayout,
        kind,
        stage,
        leafUserDeclaredParamType,
        declarator,
        &systemValueInfoStorage,
        outerParamInfo);

    {
        //
        // TODO(tfoley): The logic under these curly braces looks like a complete
        // workaround hack that is avoiding engaging with the legalization logic
        // as it is intended to work. Because it is basically uncommented, we
        // will need to perform some investigation later to figure out what problem
        // this logic is trying to address, so that we can engineer a corrected
        // solution.
        //

        auto systemSemantic = userDeclaredParamVarLayout->findAttr<IRSystemValueSemanticAttr>();
        // Validate the system value, convert to a regular parameter if this is not a valid system
        // value for a given target.
        if (systemSemantic && systemValueInfo && isSPIRV(codeGenContext->getTargetFormat()) &&
            targetBuiltinRequiresLegalization(systemValueInfo->targetVarName) &&
            ((stage == Stage::Fragment) ||
             (stage == Stage::Vertex &&
              userDeclaredParamVarLayout->usesResourceKind(LayoutResourceKind::VaryingOutput))))
        {
            ShortList<IRInst*> newOperands;
            auto opCount = userDeclaredParamVarLayout->getOperandCount();
            newOperands.reserveOverflowBuffer(opCount);
            for (UInt i = 0; i < opCount; ++i)
            {
                auto op = userDeclaredParamVarLayout->getOperand(i);
                if (op == systemSemantic)
                    continue;
                newOperands.add(op);
            }

            auto newVarLayout = builder->emitIntrinsicInst(
                userDeclaredParamVarLayout->getFullType(),
                userDeclaredParamVarLayout->getOp(),
                newOperands.getCount(),
                newOperands.getArrayView().getBuffer());

            newVarLayout->sourceLoc = userDeclaredParamVarLayout->sourceLoc;

            userDeclaredParamVarLayout->replaceUsesWith(newVarLayout);
            systemValueInfo->targetVarName = IRTargetBuiltinVarName::Unknown;
        }
    }

    // It is common that a system-value semantic will imply a specific required type
    // for an entry-point parameter that uses that semantic, and in some cases the
    // user-declared type for such a parameter in the original Slang program might
    // not match what the target requires. A lot of the complexity we have to deal
    // with here relates to needing to adapt between the user-declared and API-required
    // types for a parameter with a system-value semantic.
    //
    // We start by querying the information on the system value (if any) to determine
    // if it implies a specific required type.
    //
    IRType* requiredParamType = nullptr;
    if (systemValueInfo)
    {
        requiredParamType = systemValueInfo->requiredType;
    }

    // Aside from the case for system-value semantics, we also need to adapt the
    // type of varying parameters that are declared with an explicit pointer type
    // (currently referred to in the compiler codebase as a "user pointer" in many
    // places). In such a case we will legalize the actual varying parameter that
    // is declared for SPIR-V/GLSL to use the `UInt64` type, and then translate
    // it into a pointer at any use sites.
    //
    if (!requiredParamType && isUserPointerType(leafUserDeclaredParamType))
    {
        requiredParamType = builder->getUInt64Type();
    }

    // The recursive walk that led us to this function has already "peeled"
    // away any array types that were wrapping the `leafUserDeclaredType`,
    // but it is possible that the `requiredType` is itself an array type.
    // In such a case we want to check how the layers of array-ness wrapping
    // the `requiredType` do or do not match the layers of array-ness
    // (indicated by `declarator`) that had been wrapping the `leafUserDeclaredType`.
    //
    // We may not traverse all the way down through `requiredType` to a leaf
    // type, but we may still "peel" some number of array layers.
    //
    // The assumption that will be made after this step is that the
    // `leafUserDeclaredParamType` and the `peeledRequiredParamType` are
    // supposed to correspond to one another (even if one is an array
    // and the other isn't). If their types do not match, then code will
    // be introduced at use sites to adapt between them.
    //
    IRType* peeledRequiredParamType = requiredParamType;
    ShortList<IRArrayTypeBase*> arrayLayersPeeledFromRequiredParamType;

    for (auto dd = declarator; dd; dd = dd->next)
    {
        switch (dd->flavor)
        {
        case GlobalVaryingDeclarator::Flavor::array:
            if (auto requiredArrayParamType = as<IRArrayTypeBase>(peeledRequiredParamType))
            {
                arrayLayersPeeledFromRequiredParamType.add(requiredArrayParamType);
                peeledRequiredParamType = requiredArrayParamType->getElementType();
                continue;
            }
            break;

        default:
            break;
        }

        // As soon as we run into a mismatch (whether
        // because the declarator of the user-declared
        // type wasn't for an array, or because the
        // corresponding layer of the required type
        // wasn't an array), we break out of this loop.
        //
        break;
    }

    // Now that we've computed the required type (if any) and tried to
    // peel it so that it aligns with the array layers (if any) of
    // the user-declared type, it's time to work on constructing the
    // actual type for the legalized global varying shader parameter
    // we are going to create/declare, along with the necessary type layout.
    //
    IRType* legalizedParamType =
        peeledRequiredParamType ? peeledRequiredParamType : leafUserDeclaredParamType;
    IRTypeLayout* legalizedParamTypeLayout = leafUserDeclaredParamTypeLayout;

    // The basic flow here is that we will walk the list of outer
    // declarators that was wrapping the user-declared leaf parameter,
    // and use them to build back up any wrapping array types.
    //
    // In cases where we were able to match the user-declared array layers
    // up with one or more array layers on the required type, we will use
    // the array element count from the required type, rather than what
    // the user declared. Any mismatches this creates (e.g., if the user
    // declared more array elements than the target actually allows) will
    // need to be detected further downstream from this logic.
    //
    Count declaratorLayerCounter = 0;
    for (auto dd = declarator; dd; dd = dd->next)
    {
        Index declaratorLayerIndex = declaratorLayerCounter++;

        switch (dd->flavor)
        {
        default:
            SLANG_UNEXPECTED(
                "unhandled case of declarator in legalization of entry-point varying parameters");
            break;

        case GlobalVaryingDeclarator::Flavor::array:
        case GlobalVaryingDeclarator::Flavor::meshOutputVertices:
        case GlobalVaryingDeclarator::Flavor::meshOutputIndices:
        case GlobalVaryingDeclarator::Flavor::meshOutputPrimitives:
            {
                // The fallback option here is to use the element count from
                // the array type as declared by the user.
                //
                IRInst* elementCount = dd->elementCount;

                // If we are in the prefix of the declarators that were matched
                // up against array layers from the required parameter type,
                // then those layers will have been peeled from the required
                // type and stashed in an array. So long as we are in this prefix,
                // we will use the element count from the required parameter type,
                // instead of the user-declared parameter type.
                //
                if (declaratorLayerIndex < arrayLayersPeeledFromRequiredParamType.getCount())
                {
                    elementCount = arrayLayersPeeledFromRequiredParamType[declaratorLayerIndex]
                                       ->getElementCount();
                }

                // We can now wrap up the type of the parameter we will declare
                // with one layer of "array-ness."
                //
                auto arrayType = builder->getArrayType(legalizedParamType, elementCount);

                IRArrayTypeLayout::Builder arrayTypeLayoutBuilder(
                    builder,
                    legalizedParamTypeLayout);
                if (auto resInfo = legalizedParamTypeLayout->findSizeAttr(kind))
                {
                    // We end up re-building type layout information here, which
                    // is kind of gross since we don't have all the required logic
                    // at this point to make sure our computations are consistent
                    // with what the front-end assigned to a given shader parameter.
                    //
                    // TODO: Find a way to not have to manually do layout computation
                    // here, and instead re-use the layout information that is already
                    // present in the representation we recursed down through on
                    // the way to this function.

                    LayoutSize elementSize = resInfo->getSize();
                    LayoutSize arraySize;
                    switch (dd->flavor)
                    {
                    default:
                        arraySize = elementSize * getIntVal(elementCount);
                        break;

                    case GlobalVaryingDeclarator::Flavor::meshOutputVertices:
                    case GlobalVaryingDeclarator::Flavor::meshOutputIndices:
                    case GlobalVaryingDeclarator::Flavor::meshOutputPrimitives:
                        // Although the mesh output types behave like arrays semantically,
                        // they consume varying output slots in a way that ignores
                        // the element count (akin to how arrays of descriptors work
                        // in Vulkan).
                        //
                        arraySize = elementSize;
                        break;
                    }

                    // TODO: it is kind of gross to be re-running some
                    // of the type layout logic here.

                    arrayTypeLayoutBuilder.addResourceUsage(
                        kind,
                        resInfo->getSize() * getIntVal(elementCount));
                }
                auto arrayTypeLayout = arrayTypeLayoutBuilder.build();

                // Now that we've wrapped things up in one layer of array-ness,
                // we can swap the array-typed parameter in and keep iterating.
                //
                legalizedParamType = arrayType;
                legalizedParamTypeLayout = arrayTypeLayout;
            }
            break;
        }
    }

    // When it comes time to actually declare a global shader parameter, it will need
    // to be placed in an appropriate address space, and we will need to use
    // the correct IR pointer type opcode to represent it. The address space is
    // necessary to emit correct code for targets like SPIR-V that care
    // about address spaces, and the pointer type opcode is necessary so that
    // downstream passes on the IR can understand which of these parameters are
    // guaranteed to be immutable and/or not to alias other storage.
    //
    AddressSpace addrSpace = AddressSpace::Uniform;
    IROp ptrOpCode = kIROp_PtrType;
    switch (kind)
    {
    case LayoutResourceKind::VaryingInput:
        addrSpace = systemValueInfo ? AddressSpace::BuiltinInput : AddressSpace::Input;
        ptrOpCode = kIROp_BorrowInParamType;
        break;
    case LayoutResourceKind::VaryingOutput:
        addrSpace = systemValueInfo ? AddressSpace::BuiltinOutput : AddressSpace::Output;
        ptrOpCode = kIROp_OutParamType;
        break;
    default:
        SLANG_UNEXPECTED("unimplemented case");
        break;
    }

    // Now that we've done all that setup, we are near the point where we'll actually
    // create a representation of the value of the legalized parameter, along with
    // whatever IR instructions are needed by that representation.
    //
    ScalarizedVal legalizedParamVal;

    // For a handful of system-value semantics (notably `SV_ClipDistance` and `SV_Coverage`)
    // the Slang language allows them to be declared as non-array system values (that might allow
    // for multiple parameters using the same semantic name with different semantic indices,
    // such as `SV_ClipDistance0` vs. `SV_ClipDistance1`), but GLSL/SPIR-V only support a
    // single builtin varying with an array type. In such cases, the user-declared shader
    // parameter only maps to a single index into the array, which is given by the
    // `systemValue->arrayIndex` field.
    //
    // We detect the case where that `arrayIndex` field has been set, but the user-declared
    // shader parameter is not an array (there are no `declarator`s), and handle it with
    // some special-case logic.
    //
    // Note: Confusingly, in all cases where the `arrayIndex` field is used, the corresponding
    // system value will indicate a required type (if any) that is *not* an array type, so
    // this special-case path will end up creating a wrapping array type on its own, independent
    // of the logic above that tried to construct the `actualParamType` in a way that can
    // work for the general case.
    //
    // TODO: In principle, the right way to handle this stuff would be to have a pre-pass
    // over the varying shader parameters that computes which system-value semantics are used,
    // and the maximum semantic index for each of them. We could then allocate the global parameters
    // for these special-case system values up front with full knowledge of their required
    // element counts. Such a change would also mean that we could robustly handle entry
    // points that declare `SV_ClipDistance` as an array, or not.
    //
    if (systemValueInfo && systemValueInfo->arrayIndex >= 0 && declarator == nullptr)
    {
        switch (kind)
        {
        case LayoutResourceKind::VaryingInput:
        case LayoutResourceKind::VaryingOutput:
            break;

        default:
            SLANG_UNEXPECTED("unhandled layout unit for varying shader parameter");
            break;
        }

        // This pass maintains a cache of some of the global variables it introduces
        // to represent varying parameters, and in this case it is important to use
        // that cache because we might see multiple user-declared parameters that
        // need to map to distinct indices into the *same* global-scope variable.
        //
        // Note: we are directly using the memory of the `systemValueInfo->name` field
        // here rather than taking a copy, and thus this code assumes that the memory
        // remains in scope for the duration of this pass. That assumption should be
        // valid so long as the system-value names are coming from static string
        // constants.
        //
        UnownedTerminatedStringSlice systemValueName(systemValueInfo->name);
        auto sharedGlobalArrayInfoForSystemValue =
            context->systemNameToGlobalMap.tryGetValue(systemValueName);

        if (sharedGlobalArrayInfoForSystemValue == nullptr)
        {
            //
            // If we failed to find a pre-existing global for the builtin
            // in question, we will create one and add it to the cache.
            //

            GLSLLegalizationContext::SystemSemanticGlobal freshGlobalArrayInfo;

            // One complication we face here is that we know the global is needed,
            // and that it will be an array, but we don't yet know how many
            // elements we should declare the array to have. The right answer depends
            // on the maximum index into the global array that any user-declared
            // varying parameter maps to.
            //
            // Once *all* the varying parameters have been legalized, we should then
            // know the maximum index and be able to fill in the array element count
            // that we leave off for now.
            //
            freshGlobalArrayInfo.maxIndex = Count(systemValueInfo->arrayIndex);

            // Set the array size to 0, to mean it is unsized
            auto arrayType = builder->getArrayType(legalizedParamType, 0);

            auto accessQualifier = AccessQualifier::ReadWrite;
            if (kind == LayoutResourceKind::VaryingInput)
                accessQualifier = AccessQualifier::Immutable;
            IRType* paramType = builder->getPtrType(
                ptrOpCode,
                arrayType,
                accessQualifier,
                addrSpace,
                builder->getDefaultBufferLayoutType());

            auto globalParam = addGlobalParam(builder->getModule(), paramType);
            moveValueBefore(globalParam, builder->getFunc());

            builder->addImportDecoration(globalParam, systemValueName);

            // TODO(tfoley): This logic is using the `actualParamTypeLayout`
            // which corresponds to the `actualParamType`, but that layout
            // is almost by definition inaccurate, since the `globalParam`
            // that was just created above is an *array* of the `actualParamType`.
            //
            createVarLayoutForLegalizedGlobalParam(
                context,
                globalParam,
                builder,
                userDeclaredParamVarLayout,
                legalizedParamTypeLayout,
                kind,
                bindingIndex,
                bindingSpace,
                declarator,
                outerParamInfo,
                systemValueInfo);

            freshGlobalArrayInfo.globalParam = globalParam;

            sharedGlobalArrayInfoForSystemValue = &context->systemNameToGlobalMap.getOrAddValue(
                systemValueName,
                freshGlobalArrayInfo);
        }

        // Based on the array index that is needed for this particular
        // user-declared parameter, we can update the maximum index that
        // is needed for the global array that will be shared by all
        // varying parameters with the same system-value semantic.
        //
        sharedGlobalArrayInfoForSystemValue->addIndex(systemValueInfo->arrayIndex);

        // We need to package up a `ScalarizedVal` to represent this shader parameter.
        // The global parameter that was allocated above is already a pointer to an
        // array, so it might seem like we could simply emit a `getElementPtr` and
        // be done, but we can't just emit that operation at the global scope of an
        // IR module, and instead need to ensure that a distinct `getElementPtr`
        // is emitted at each relevant use site that references the original varying
        // parameter that we are legalizing.
        //
        // To ensure that we only emit the indexing operation when and where it is
        // needed, we will encode the indexing as a specialized form of `ScalarizedVal`.
        //
        {
            auto sharedGlobalArrayPtr = sharedGlobalArrayInfoForSystemValue->globalParam;
            ScalarizedVal sharedGlobalArrayVal = ScalarizedVal::address(sharedGlobalArrayPtr);

            RefPtr<ScalarizedArrayIndexValImpl> indexingInfo = new ScalarizedArrayIndexValImpl();
            indexingInfo->arrayVal = sharedGlobalArrayVal;
            indexingInfo->index = systemValueInfo->arrayIndex;
            indexingInfo->elementType = legalizedParamType;
            legalizedParamVal = ScalarizedVal::scalarizedArrayIndex(indexingInfo);
        }
    }
    else
    {
        // The standard case is that we will create a new global-scope varying
        // shader parameter to replace the entry-point varying parameter. In
        // all cases the new parameter will use a pointer type, into the
        // appropriate address space for a varying input/output.
        //
        IRType* legalizedParamPtrType = builder->getPtrType(
            ptrOpCode,
            legalizedParamType,
            addrSpace,
            builder->getDefaultBufferLayoutType());
        auto legalizedParamPtr = addGlobalParam(builder->getModule(), legalizedParamPtrType);
        moveValueBefore(legalizedParamPtr, builder->getFunc());

        legalizedParamVal = ScalarizedVal::address(legalizedParamPtr);

        if (!systemValueInfo && nameHintSB.getLength())
        {
            builder->addNameHintDecoration(legalizedParamPtr, nameHintSB.getUnownedSlice());
        }

        createVarLayoutForLegalizedGlobalParam(
            context,
            legalizedParamPtr,
            builder,
            userDeclaredParamVarLayout,
            legalizedParamTypeLayout,
            kind,
            bindingIndex,
            bindingSpace,
            declarator,
            outerParamInfo,
            systemValueInfo);
    }

    // At this point we've created the `legalizedParamVal` that will
    // represent this particular leaf user-declared parameter. The
    // logic that called down into this function will either aggregate
    // that `ScalarizedVal` together with others to form a larger
    // legalized value to represent something like a `struct`-typed
    // varying shader parameter, or it might be the top-level logic
    // that will set about replacing use sites of a user-declared
    // parameter to use the new legalized representation.
    //
    // The final detail we need to deal with before we can hand off
    // the value that we've created is that the Slang IR type of
    // the parameter we created (`legalizedParamType`) might not
    // match the Slang IR type that the user declared
    // (`leafUserDeclaredParamType`).
    //
    // In such cases, we need to wrap up the `legalizedParamVal`
    // with enough information that downstream logic can try to
    // adapt from one type to the other, as needed.
    //
    if (requiredParamType)
    {
        // In the model that we use for adapting types, the two
        // types involved are the "actual" type (the type of the
        // actual IR values that represent all or part of the
        // parameter), and the "pretend" type (the type that we
        // need to pretend like the parameter has, to make it
        // match up with the user's expectations).
        //
        auto leafPretendType = leafUserDeclaredParamType;

        // In order to know if we need any adapter logic, we start
        // by wrapping up the type of the leaf user-declared parameter
        // in all the relevant layers corresponding to the
        // declarators that surrounded it.
        //
        SLANG_ASSERT(leafPretendType);
        auto pretendType = wrapTypeUsingDeclarators(builder, leafPretendType, declarator);
        auto actualType = legalizedParamType;
        SLANG_ASSERT(actualType);
        SLANG_ASSERT(pretendType);
        if (!isTypeEqual(actualType, pretendType))
        {

            // If the types don't match, we create an adapter to represent
            // the need to deal with the mismatch.
            //
            RefPtr<ScalarizedTypeAdapterValImpl> typeAdapter = new ScalarizedTypeAdapterValImpl;
            typeAdapter->actualType = actualType;
            typeAdapter->pretendType = pretendType;
            typeAdapter->val = legalizedParamVal;
            legalizedParamVal = ScalarizedVal::typeAdapter(typeAdapter);

            // If the variable is a system value, and the required (system-provided) array size
            // is smaller than the user-declared array size, we need to issue an error, since
            // we don't have a way to fill in the additional elements.
            //
            if (auto requiredArrayType = as<IRArrayTypeBase>(requiredParamType))
            {
                // Find first array declarator and handle size mismatch
                for (auto dd = declarator; dd; dd = dd->next)
                {
                    if (dd->flavor != GlobalVaryingDeclarator::Flavor::array)
                        continue;

                    // Compare the array size
                    auto declaredArraySize = dd->elementCount;
                    auto requiredArraySize = requiredArrayType->getElementCount();
                    if (declaredArraySize == requiredArraySize)
                        break;

                    auto toSize = getIntVal(requiredArraySize);
                    auto fromSize = getIntVal(declaredArraySize);
                    if (toSize < fromSize)
                    {
                        context->getSink()->diagnose(
                            Diagnostics::CannotConvertArrayOfSmallerToLargerSize{
                                .sourceSize = fromSize,
                                .targetSize = toSize,
                                .location = userDeclaredParamVarLayout->sourceLoc});
                    }
                }
            }
        }
    }

    return legalizedParamVal;
}

/// Returns whether an array element type is SoA-split per field. Only
/// aggregates split; the implemented criterion is "the element type splits
/// at all" — even a single-field struct qualifies, because it then yields
/// one varying *per element* once unrolled. A scalar, vector or matrix
/// array stays a single variable whose layout size already accounts for
/// all of its elements — N consecutive Locations — so the next sibling
/// starts past it and no overlap can arise. The overlap that unrolling
/// prevents exists only because a split element turns one field into
/// several variables that each re-anchor at the field's struct offset.
static bool isArrayElementTypeSplitPerField(IRType* elementType)
{
    if (as<IRStructType>(elementType))
        return true;
    if (auto innerArray = as<IRArrayType>(elementType))
        return isArrayElementTypeSplitPerField(innerArray->getElementType());
    return false;
}

/// Returns whether a type transitively contains a system-value semantic
/// field (a field whose key carries an `sv_*` semantic). Such fields map
/// to singleton builtins (gl_Position, gl_ClipDistance, gl_TessLevel*, …):
/// unrolling the enclosing array would either alias every element onto
/// builtin slot 0 (the arrayed-semantic special case keys off the semantic
/// index) or declare the same builtin twice, so arrays of aggregates with
/// system-value fields keep the pre-existing single-variable path instead.
static bool typeContainsSystemValueSemantic(IRType* type)
{
    if (auto structType = as<IRStructType>(type))
    {
        for (auto field : structType->getFields())
        {
            if (auto semanticDecor = field->getKey()->findDecoration<IRSemanticDecoration>())
            {
                if (semanticDecor->getSemanticName().startsWithCaseInsensitive(toSlice("sv_")))
                    return true;
            }
            if (typeContainsSystemValueSemantic(field->getFieldType()))
                return true;
        }
        return false;
    }
    if (auto arrayType = as<IRArrayTypeBase>(type))
        return typeContainsSystemValueSemantic(arrayType->getElementType());
    return false;
}

/// Distinguishes the outermost array dimension a stage wraps around each
/// invocation from user arrays. Geometry-shader vertex inputs and
/// hull/domain patch inputs (which `legalizePatchParam` converts to plain
/// arrays while hardcoding Stage::Hull for both) are that per-vertex
/// dimension: it costs no Locations, so all its elements keep the
/// enclosing bindingIndex and it must stay one arrayed variable. Any array
/// reached with an enclosing declarator is nested inside such a dimension
/// and is a user array.
///
/// Stage::Domain is deliberately absent: domain patch *inputs* arrive with
/// the hardcoded Stage::Hull, so (Domain, VaryingInput, no declarator) is
/// only reachable by a domain patch-constant parameter — per-patch data
/// that costs Locations and must unroll like any other user array.
static bool isPerVertexArrayDimension(
    Stage stage,
    LayoutResourceKind kind,
    GlobalVaryingDeclarator* declarator)
{
    if (declarator)
        return false;
    if (kind != LayoutResourceKind::VaryingInput)
        return false;
    return stage == Stage::Geometry || stage == Stage::Hull;
}

ScalarizedVal createGLSLGlobalVaryingsImpl(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRBuilder* builder,
    IRType* type,
    IRVarLayout* varLayout,
    IRTypeLayout* typeLayout,
    LayoutResourceKind kind,
    Stage stage,
    UInt bindingIndex,
    UInt bindingSpace,
    GlobalVaryingDeclarator* declarator,
    OuterParamInfoLink* outerParamInfo,
    IRInst* leafVar,
    StringBuilder& nameHintSB)
{
    if (as<IRVoidType>(type))
    {
        return ScalarizedVal();
    }
    else if (as<IRBasicType>(type))
    {
        return createSimpleGLSLGlobalVarying(
            context,
            codeGenContext,
            builder,
            type,
            varLayout,
            typeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            declarator,
            outerParamInfo,
            nameHintSB);
    }
    else if (as<IRVectorType>(type))
    {
        return createSimpleGLSLGlobalVarying(
            context,
            codeGenContext,
            builder,
            type,
            varLayout,
            typeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            declarator,
            outerParamInfo,
            nameHintSB);
    }
    else if (as<IRMatrixType>(type))
    {
        // TODO: a matrix-type varying should probably be handled like an array of rows
        return createSimpleGLSLGlobalVarying(
            context,
            codeGenContext,
            builder,
            type,
            varLayout,
            typeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            declarator,
            outerParamInfo,
            nameHintSB);
    }
    else if (auto arrayType = as<IRArrayType>(type))
    {
        // We will need to SOA-ize any nested types.

        auto elementType = arrayType->getElementType();
        auto elementCount = arrayType->getElementCount();
        auto arrayLayout = as<IRArrayTypeLayout>(typeLayout);
        SLANG_ASSERT(arrayLayout);
        auto elementTypeLayout = arrayLayout->getElementTypeLayout();

        // An array whose elements are SoA-split must be unrolled into one
        // varying per element per field: the per-field split below would
        // otherwise place every field's array at the *element's* field
        // offsets, so element fields past the first overlap their siblings
        // (e.g. `struct Nested { float a; float b; } Nested n[2];` would
        // emit `n_a : float[2]` at Location 0 and `n_b : float[2]` at
        // Location 1, overlapping at 1). Unrolling and stepping the
        // bindingIndex by each element's location count lays the leaves out
        // element-major (`n_0_a`@0, `n_0_b`@1, `n_1_a`@2, `n_1_b`@3), which
        // is exactly what reflection reports for such a field. The arrayed
        // dimensions of geometry inputs and hull/domain patch inputs (the
        // latter arrive with a hardcoded Stage::Hull — see
        // `legalizePatchParam`) are excluded: they are the per-vertex
        // (per-control-point) dimension and cost no Locations, so they keep
        // the single arrayed variable below.
        if (auto elementCountVal = as<IRIntLit>(elementCount);
            elementCountVal && elementCountVal->getValue() != 0 &&
            !isPerVertexArrayDimension(stage, kind, declarator) &&
            isArrayElementTypeSplitPerField(elementType) &&
            !typeContainsSystemValueSemantic(elementType))
        {
            // The element's own layout states how many locations one element
            // consumes; every element starts that far past the previous one.
            // The fallback covers shapes whose layout carries a size only on
            // the array, not on the element; varying array layouts are exact
            // multiples of the element size (no per-array padding), and the
            // assert keeps that honest — a rounded-down stride would silently
            // reintroduce the overlap this branch exists to remove.
            UInt elementStride = 0;
            if (auto elementSizeAttr = elementTypeLayout->findSizeAttr(kind))
            {
                elementStride = elementSizeAttr->getFiniteSize();
            }
            else if (auto arraySizeAttr = arrayLayout->findSizeAttr(kind))
            {
                auto arraySize = arraySizeAttr->getFiniteSize();
                auto count = UInt(elementCountVal->getValue());
                SLANG_RELEASE_ASSERT(arraySize % count == 0);
                elementStride = arraySize / count;
            }

            // Elements that consume zero varying Locations can never overlap,
            // so there is nothing to disambiguate: keep the single arrayed
            // variable. With the system-value exclusion above, this arises
            // for zero-footprint aggregates (an empty struct) or a layout
            // with no size attr for `kind`.
            if (elementStride != 0)
            {
                RefPtr<ScalarizedTupleValImpl> tupleValImpl = new ScalarizedTupleValImpl();
                tupleValImpl->isElementArray = true;
                tupleValImpl->enclosingDimPending = (declarator != nullptr);
                if (declarator)
                    tupleValImpl->enclosingDimCount = declarator->elementCount;

                auto nameSBLength = nameHintSB.getLength();
                for (Index ii = 0; ii < Index(elementCountVal->getValue()); ++ii)
                {
                    nameHintSB.reduceLength(nameSBLength);
                    nameHintSB << "." << ii;
                    auto elemVal = createGLSLGlobalVaryingsImpl(
                        context,
                        codeGenContext,
                        builder,
                        elementType,
                        varLayout,
                        elementTypeLayout,
                        kind,
                        stage,
                        bindingIndex + UInt(ii) * elementStride,
                        bindingSpace,
                        declarator,
                        outerParamInfo,
                        leafVar,
                        nameHintSB);
                    ScalarizedTupleValImpl::Element element = {};
                    // The gate above guarantees the element SoA-splits, so
                    // the recursion always yields a tuple.
                    SLANG_ASSERT(elemVal.flavor == ScalarizedVal::Flavor::tuple);
                    element.val = elemVal;
                    tupleValImpl->elements.add(element);
                }
                nameHintSB.reduceLength(nameSBLength);

                // `type` names the array of each element's full type, so that
                // subscripting and materializing peel exactly one layer to
                // select an element (see ScalarizedTupleValImpl::isElementArray).
                // The raw `arrayType->getElementType()` is the pre-wrapping
                // element type; each element that SoA-split carries the
                // enclosing (declarator-wrapped) dimensions in its own tuple
                // `type`, which is the full type needed here. Under the gate
                // above, the element type is a struct or an array chain
                // bottoming out at a struct, so the recursion returns a tuple
                // for every element and the first element's `type` is
                // representative (all are built from the same `elementType`
                // and `declarator`).
                SLANG_ASSERT(tupleValImpl->elements.getCount() != 0);
                SLANG_ASSERT(tupleValImpl->elements[0].val.flavor == ScalarizedVal::Flavor::tuple);
                IRType* elementFullType =
                    as<ScalarizedTupleValImpl>(tupleValImpl->elements[0].val.impl)->type;
                tupleValImpl->type = builder->getArrayType(elementFullType, elementCount);
                return ScalarizedVal::tuple(tupleValImpl);
            }
        }

        GlobalVaryingDeclarator arrayDeclarator;
        arrayDeclarator.flavor = GlobalVaryingDeclarator::Flavor::array;
        arrayDeclarator.elementCount = elementCount;
        arrayDeclarator.next = declarator;

        return createGLSLGlobalVaryingsImpl(
            context,
            codeGenContext,
            builder,
            elementType,
            varLayout,
            elementTypeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            &arrayDeclarator,
            outerParamInfo,
            leafVar,
            nameHintSB);
    }
    else if (auto meshOutputType = as<IRMeshOutputType>(type))
    {
        // We will need to SOA-ize any nested types.
        // TODO: Ellie, deduplicate with the above case?

        auto elementType = meshOutputType->getElementType();
        auto arrayLayout = as<IRArrayTypeLayout>(typeLayout);
        SLANG_ASSERT(arrayLayout);
        auto elementTypeLayout = arrayLayout->getElementTypeLayout();

        GlobalVaryingDeclarator arrayDeclarator;
        switch (type->getOp())
        {
            using F = GlobalVaryingDeclarator::Flavor;
        case kIROp_VerticesType:
            arrayDeclarator.flavor = F::meshOutputVertices;
            break;
        case kIROp_IndicesType:
            arrayDeclarator.flavor = F::meshOutputIndices;
            break;
        case kIROp_PrimitivesType:
            arrayDeclarator.flavor = F::meshOutputPrimitives;
            break;
        default:
            SLANG_UNEXPECTED("Unhandled mesh output type");
        }
        arrayDeclarator.elementCount = meshOutputType->getMaxElementCount();
        arrayDeclarator.next = declarator;

        return createGLSLGlobalVaryingsImpl(
            context,
            codeGenContext,
            builder,
            elementType,
            varLayout,
            elementTypeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            &arrayDeclarator,
            outerParamInfo,
            leafVar,
            nameHintSB);
    }
    else if (auto streamType = as<IRHLSLStreamOutputType>(type))
    {
        auto elementType = streamType->getElementType();
        auto streamLayout = as<IRStreamOutputTypeLayout>(typeLayout);
        SLANG_ASSERT(streamLayout);
        auto elementTypeLayout = streamLayout->getElementTypeLayout();

        return createGLSLGlobalVaryingsImpl(
            context,
            codeGenContext,
            builder,
            elementType,
            varLayout,
            elementTypeLayout,
            kind,
            stage,
            bindingIndex,
            bindingSpace,
            declarator,
            outerParamInfo,
            leafVar,
            nameHintSB);
    }
    else if (auto structType = as<IRStructType>(type))
    {
        // We need to recurse down into the individual fields,
        // and generate a variable for each of them.

        auto structTypeLayout = as<IRStructTypeLayout>(typeLayout);
        SLANG_ASSERT(structTypeLayout);
        RefPtr<ScalarizedTupleValImpl> tupleValImpl = new ScalarizedTupleValImpl();

        // Since we are going to recurse into struct fields,
        // we need to create a new node in `outerParamInfo` to keep track of
        // the access chain to get to the new leafVar.
        OuterParamInfoLink fieldParentInfo;
        fieldParentInfo.next = outerParamInfo;

        // Construct the actual type for the tuple (including any outer arrays)
        IRType* fullType = type;
        for (auto dd = declarator; dd; dd = dd->next)
        {
            switch (dd->flavor)
            {
            case GlobalVaryingDeclarator::Flavor::meshOutputVertices:
            case GlobalVaryingDeclarator::Flavor::meshOutputIndices:
            case GlobalVaryingDeclarator::Flavor::meshOutputPrimitives:
            case GlobalVaryingDeclarator::Flavor::array:
                {
                    fullType = builder->getArrayType(fullType, dd->elementCount);
                }
                break;
            }
        }

        tupleValImpl->type = fullType;

        // Okay, we want to walk through the fields here, and
        // generate one variable for each.
        UInt fieldCounter = 0;
        auto nameSBLength = nameHintSB.getLength();

        for (auto field : structType->getFields())
        {
            UInt fieldIndex = fieldCounter++;

            auto fieldLayout = structTypeLayout->getFieldLayout(fieldIndex);

            UInt fieldBindingIndex = bindingIndex;
            UInt fieldBindingSpace = bindingSpace;
            if (auto fieldResInfo = fieldLayout->findOffsetAttr(kind))
            {
                fieldBindingIndex += fieldResInfo->getOffset();
                fieldBindingSpace += fieldResInfo->getSpace();
            }
            nameHintSB.reduceLength(nameSBLength);
            if (auto fieldNameHint = field->getKey()->findDecoration<IRNameHintDecoration>())
            {
                if (nameHintSB.getLength() != 0)
                    nameHintSB << ".";
                nameHintSB << fieldNameHint->getName();
            }
            fieldParentInfo.outerParam = field;
            auto fieldVal = createGLSLGlobalVaryingsImpl(
                context,
                codeGenContext,
                builder,
                field->getFieldType(),
                fieldLayout,
                fieldLayout->getTypeLayout(),
                kind,
                stage,
                fieldBindingIndex,
                fieldBindingSpace,
                declarator,
                &fieldParentInfo,
                field,
                nameHintSB);

            ScalarizedTupleValImpl::Element element = {};
            if (fieldVal.flavor != ScalarizedVal::Flavor::none)
                element.val = fieldVal;
            element.key = field->getKey();

            tupleValImpl->elements.add(element);
        }

        return ScalarizedVal::tuple(tupleValImpl);
    }

    // Default case is to fall back on the simple behavior
    return createSimpleGLSLGlobalVarying(
        context,
        codeGenContext,
        builder,
        type,
        varLayout,
        typeLayout,
        kind,
        stage,
        bindingIndex,
        bindingSpace,
        declarator,
        outerParamInfo,
        nameHintSB);
}

ScalarizedVal createGLSLGlobalVaryings(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRBuilder* builder,
    IRType* type,
    IRVarLayout* layout,
    LayoutResourceKind kind,
    Stage stage,
    IRInst* leafVar)
{
    UInt bindingIndex = 0;
    UInt bindingSpace = 0;
    if (auto rr = layout->findOffsetAttr(kind))
    {
        bindingIndex = rr->getOffset();
        bindingSpace = rr->getSpace();
    }
    StringBuilder namehintSB;
    if (auto nameHint = leafVar->findDecoration<IRNameHintDecoration>())
    {
        if (leafVar->getOp() == kIROp_Func)
            namehintSB << "entryPointParam_";
        namehintSB << nameHint->getName();
    }
    OuterParamInfoLink outerParamInfo;
    outerParamInfo.next = nullptr;
    outerParamInfo.outerParam = leafVar;

    GlobalVaryingDeclarator* declarator = nullptr;
    GlobalVaryingDeclarator arrayDeclarator;
    if (stage == Stage::Hull && kind == LayoutResourceKind::VaryingOutput)
    {
        // Hull shader's output should be materialized into an array.
        auto outputControlPointsDecor =
            context->entryPointFunc->findDecoration<IROutputControlPointsDecoration>();
        if (outputControlPointsDecor)
        {
            arrayDeclarator.flavor = GlobalVaryingDeclarator::Flavor::array;
            arrayDeclarator.next = nullptr;
            arrayDeclarator.elementCount = outputControlPointsDecor->getControlPointCount();
            declarator = &arrayDeclarator;
        }
    }

    return createGLSLGlobalVaryingsImpl(
        context,
        codeGenContext,
        builder,
        type,
        layout,
        layout->getTypeLayout(),
        kind,
        stage,
        bindingIndex,
        bindingSpace,
        declarator,
        &outerParamInfo,
        leafVar,
        namehintSB);
}

ScalarizedVal extractField(
    IRBuilder* builder,
    ScalarizedVal const& val,
    // Pass ~0 in to search for the index via the key
    UInt fieldIndex,
    IRStructKey* fieldKey)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return ScalarizedVal();

    case ScalarizedVal::Flavor::value:
        {
            auto fieldType = getFieldType(val.irValue->getDataType(), fieldKey);
            if (!fieldType)
                return ScalarizedVal();
            return ScalarizedVal::value(
                builder->emitFieldExtract(fieldType, val.irValue, fieldKey));
        }

    case ScalarizedVal::Flavor::address:
        {
            auto ptrType = as<IRPtrTypeBase>(val.irValue->getDataType());
            auto valType = ptrType->getValueType();
            auto fieldType = getFieldType(valType, fieldKey);
            if (!fieldType)
                return ScalarizedVal();
            auto fieldPtrType = builder->getPtrType(
                ptrType->getOp(),
                fieldType,
                ptrType->getAccessQualifier(),
                ptrType->getAddressSpace(),
                ptrType->getDataLayout());
            return ScalarizedVal::address(
                builder->emitFieldAddress(fieldPtrType, val.irValue, fieldKey));
        }

    case ScalarizedVal::Flavor::tuple:
        {
            auto tupleVal = as<ScalarizedTupleValImpl>(val.impl);
            if (tupleVal->isElementArray)
            {
                // An element-array tuple is indexed by array element, never by
                // struct field. A field extract reaching here means the caller
                // is treating an element-array tuple as a struct, which no
                // valid shape produces.
                SLANG_UNEXPECTED("field extract on an unrolled array value");
            }
            const auto& es = tupleVal->elements;
            if (fieldIndex == kMaxUInt)
            {
                for (fieldIndex = 0; fieldIndex < (UInt)es.getCount(); ++fieldIndex)
                {
                    if (es[fieldIndex].key == fieldKey)
                    {
                        break;
                    }
                }
                if (fieldIndex >= (UInt)es.getCount())
                {
                    SLANG_UNEXPECTED("Unable to find field index from struct key");
                }
            }
            return es[fieldIndex].val;
        }

    default:
        SLANG_UNEXPECTED("unimplemented");
        UNREACHABLE_RETURN(ScalarizedVal());
    }
}

IRInst* convertMaterializedValue(IRBuilder* builder, IRInst* val, IRType* toType, IRType* fromType)
{
    if (auto fromVector = as<IRVectorType>(fromType))
    {
        if (auto toVector = as<IRVectorType>(toType))
        {
            if (fromVector->getElementCount() != toVector->getElementCount())
            {
                fromType = builder->getVectorType(
                    fromVector->getElementType(),
                    toVector->getElementCount());
                val = builder->emitVectorReshape(fromType, val);
            }
        }
        else if (as<IRBasicType>(toType))
        {
            UInt index = 0;
            val = builder->emitSwizzle(fromVector->getElementType(), val, 1, &index);
        }
    }
    else if (auto fromArray = as<IRArrayTypeBase>(fromType))
    {
        if (as<IRBasicType>(toType))
        {
            val = builder->emitElementExtract(
                fromArray->getElementType(),
                val,
                builder->getIntValue(builder->getIntType(), 0));
        }
        else if (auto toArray = as<IRArrayTypeBase>(toType))
        {
            // If array sizes or element types differ, we need to reshape the array
            List<IRInst*> elements;

            // Get array sizes once
            auto fromSize = getIntVal(fromArray->getElementCount());
            auto toSize = getIntVal(toArray->getElementCount());

            // Extract elements one at a time up to the minimum
            // size, between the source and destination.
            //
            auto limit = fromSize < toSize ? fromSize : toSize;
            for (Index i = 0; i < limit; i++)
            {
                auto element = builder->emitElementExtract(
                    fromArray->getElementType(),
                    val,
                    builder->getIntValue(builder->getIntType(), i));
                element = convertMaterializedValue(
                    builder,
                    element,
                    toArray->getElementType(),
                    fromArray->getElementType());
                elements.add(element);
            }

            if (fromSize < toSize)
            {
                // Fill remaining elements with default value up to target size
                auto elementType = toArray->getElementType();
                auto defaultValue = builder->emitDefaultConstruct(elementType);
                for (Index i = fromSize; i < toSize; i++)
                {
                    elements.add(defaultValue);
                }
            }

            val = builder->emitMakeArray(toType, elements.getCount(), elements.getBuffer());
        }
    }
    else if (auto toArray = as<IRArrayType>(toType))
    {
        // Handle scalar-to-array conversion for tessellation factors
        if (as<IRBasicType>(fromType))
        {
            // Convert the scalar value to the array's element type first
            auto arrayElementType = toArray->getElementType();
            auto convertedVal = builder->emitCast(arrayElementType, val);
            val = builder->emitMakeArrayFromElement(toType, convertedVal);
            return val;
        }
    }
    return builder->emitCast(toType, val);
}

ScalarizedVal adaptType(IRBuilder* builder, IRInst* val, IRType* toType, IRType* fromType)
{
    return ScalarizedVal::value(convertMaterializedValue(builder, val, toType, fromType));
}

ScalarizedVal adaptType(
    IRBuilder* builder,
    ScalarizedVal const& val,
    IRType* toType,
    IRType* fromType)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return ScalarizedVal();

    case ScalarizedVal::Flavor::value:
        return adaptType(builder, val.irValue, toType, fromType);
        break;

    case ScalarizedVal::Flavor::address:
        {
            RefPtr<ScalarizedTypeAdapterValImpl> impl = new ScalarizedTypeAdapterValImpl;
            SLANG_ASSERT(fromType);
            SLANG_ASSERT(toType);
            impl->actualType = fromType;
            impl->pretendType = toType;
            impl->val = val;
            return ScalarizedVal::typeAdapter(impl);
        }
        break;
    case ScalarizedVal::Flavor::arrayIndex:
        {
            auto arrayImpl = as<ScalarizedArrayIndexValImpl>(val.impl);
            auto elementVal =
                getSubscriptVal(builder, fromType, arrayImpl->arrayVal, arrayImpl->index);
            return adaptType(builder, elementVal, toType, fromType);
        }
        break;
    default:
        SLANG_UNEXPECTED("unimplemented");
        UNREACHABLE_RETURN(ScalarizedVal());
    }
}

/// The full type of the value that `val` represents, peeling any pointer.
/// Element-array tuples name `Array<elementFullType, count>` in `type`, so
/// the full type of an element val is what `type` names the array of.
static IRType* getScalarizedValType(ScalarizedVal const& val)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::value:
        return val.irValue->getDataType();
    case ScalarizedVal::Flavor::address:
        return as<IRPtrTypeBase>(val.irValue->getDataType())->getValueType();
    case ScalarizedVal::Flavor::tuple:
        return as<ScalarizedTupleValImpl>(val.impl)->type;
    case ScalarizedVal::Flavor::typeAdapter:
        // The adapter's pretend type is the full type the value logically
        // has; the actual type only differs in how the leaf is stored.
        return as<ScalarizedTypeAdapterValImpl>(val.impl)->pretendType;
    default:
        // `none` has no value at all; `arrayIndex` and `fakeIndirection`
        // never wrap an array-shaped value here (arrayIndex is only built
        // for system-value shared-global leaves).
        SLANG_UNEXPECTED("no value type for this scalarized value");
        UNREACHABLE_RETURN(nullptr);
    }
}

/// The element type of the array that `val` represents as a single value,
/// for plain IR values and tuples alike. An element-array tuple can be
/// assigned from or subscripted through any of these shapes.
static IRType* getArrayElementTypeOfVal(ScalarizedVal const& val)
{
    auto arrayType = as<IRArrayTypeBase>(getScalarizedValType(val));
    SLANG_RELEASE_ASSERT(arrayType);
    return arrayType->getElementType();
}

void assign(
    IRBuilder* builder,
    ScalarizedVal const& left,
    ScalarizedVal const& right,
    // Pass nullptr for an unindexed write (for everything but mesh shaders)
    IRInst* index = nullptr)
{
    switch (left.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return;
    case ScalarizedVal::Flavor::arrayIndex:
        {
            // Get the rhs value
            auto rhs = materializeValue(builder, right);

            // Determine the index
            auto leftArrayIndexVal = as<ScalarizedArrayIndexValImpl>(left.impl);
            auto leftVal = getSubscriptVal(
                builder,
                leftArrayIndexVal->elementType,
                leftArrayIndexVal->arrayVal,
                leftArrayIndexVal->index);
            builder->emitStore(leftVal.irValue, rhs);

            break;
        }
    case ScalarizedVal::Flavor::address:
        {
            switch (right.flavor)
            {
            case ScalarizedVal::Flavor::value:
                {
                    auto address = left.irValue;
                    if (index)
                    {
                        address = builder->emitElementAddress(
                            builder->getPtrType(right.irValue->getFullType()),
                            left.irValue,
                            index);
                    }
                    builder->emitStore(address, right.irValue);
                    break;
                }
            case ScalarizedVal::Flavor::tuple:
                {
                    // We are assigning from a tuple to a destination
                    // that is not a tuple. We will perform assignment
                    // element-by-element.
                    auto rightTupleVal = as<ScalarizedTupleValImpl>(right.impl);
                    if (rightTupleVal->isElementArray)
                    {
                        // The right side is an element-array tuple and the
                        // left side holds the array as one value, so write it
                        // element by element, mirroring how
                        // `materializeTupleValue` reads such an array back.
                        // The destination is subscripted with its own element
                        // type: assign is only invoked on type-matched pairs,
                        // and the left side's type is the one that describes
                        // the destination.
                        auto leftElementType = getArrayElementTypeOfVal(left);
                        auto rightElementCount = rightTupleVal->elements.getCount();
                        for (Index ee = 0; ee < rightElementCount; ++ee)
                        {
                            auto leftElementVal =
                                getSubscriptVal(builder, leftElementType, left, (UInt)ee);
                            assign(builder, leftElementVal, rightTupleVal->elements[ee].val, index);
                        }
                        break;
                    }
                    Index elementCount = rightTupleVal->elements.getCount();

                    for (Index ee = 0; ee < elementCount; ++ee)
                    {
                        auto rightElement = rightTupleVal->elements[ee];
                        auto leftElementVal = extractField(builder, left, ee, rightElement.key);
                        assign(builder, leftElementVal, rightElement.val, index);
                    }
                    break;
                }

            default:
                {
                    auto materializedVal = materializeValue(builder, right);
                    assign(builder, left, ScalarizedVal::value(materializedVal), index);
                }
                break;
            }
            break;
        }
    case ScalarizedVal::Flavor::tuple:
        {
            // We have a tuple, so we are going to need to try and assign
            // to each of its constituent fields.
            auto leftTupleVal = as<ScalarizedTupleValImpl>(left.impl);
            if (leftTupleVal->isElementArray)
            {
                // The left side is an element-array tuple. Decompose the
                // right side element by element — the write-side counterpart
                // of `materializeTupleValue`'s per-element read. Without
                // this, a field extract on the (array-typed) right side
                // yields nothing and the assignment degenerates into stores
                // of `void_constant`.
                //
                // No producer hands an element-array tuple as the right side
                // (reads of unrolled varyings materialize to plain IR values
                // first), so that combination is rejected rather than
                // handled.
                if (auto rightTupleVal = as<ScalarizedTupleValImpl>(right.impl);
                    rightTupleVal && rightTupleVal->isElementArray)
                {
                    SLANG_UNEXPECTED("assignment between two element-array tuples");
                }
                auto rightElementType = getArrayElementTypeOfVal(right);
                auto leftElementCount = leftTupleVal->elements.getCount();
                for (Index ee = 0; ee < leftElementCount; ++ee)
                {
                    auto rightElementVal =
                        getSubscriptVal(builder, rightElementType, right, (UInt)ee);
                    assign(builder, leftTupleVal->elements[ee].val, rightElementVal, index);
                }
                break;
            }
            Index elementCount = leftTupleVal->elements.getCount();

            for (Index ee = 0; ee < elementCount; ++ee)
            {
                auto rightElementVal =
                    extractField(builder, right, ee, leftTupleVal->elements[ee].key);
                assign(builder, leftTupleVal->elements[ee].val, rightElementVal, index);
            }
            break;
        }
    case ScalarizedVal::Flavor::typeAdapter:
        {
            // We are trying to assign to something that had its type adjusted,
            // so we will need to adjust the type of the right-hand side first.
            //
            // In this case we are converting to the actual type of the GLSL variable,
            // from the "pretend" type that it had in the IR before.
            auto typeAdapter = as<ScalarizedTypeAdapterValImpl>(left.impl);
            auto adaptedRight =
                adaptType(builder, right, typeAdapter->actualType, typeAdapter->pretendType);
            assign(builder, typeAdapter->val, adaptedRight, index);
            break;
        }
    default:
        {
            SLANG_UNEXPECTED("unimplemented");
            break;
        }
    }
}

/// Subscripts every leaf of `val` by `indexVal`, preserving tuple structure.
///
/// This applies when `indexVal` addresses an arrayed dimension that *encloses*
/// a value the legalization pass has already split. Consider a hull shader
/// output:
///
///     struct Nested { float a; float b; }
///     struct HSOut { float4 pos : SV_Position; Nested n[2]; }
///     HSOut main() { ... }
///
/// The user array `n` is unrolled into one global per element per field, each
/// already arrayed over control points (`n_0_a : float[outputPoints]`).
/// Selecting one control point of the whole output therefore means indexing
/// the arrayed global inside every leaf. The tuple shape itself is unchanged;
/// a struct tuple's `type` drops the indexed (outermost) layer, while an
/// element-array tuple's `type` keeps the user-array layer and is rebuilt
/// from the subscripted elements, because the indexed dimension lives inside
/// each element's full type, not at the tuple's own outer layer.
static ScalarizedVal getSubscriptValThroughOuterArray(
    IRBuilder* builder,
    ScalarizedVal const& val,
    IRInst* indexVal)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::address:
        {
            auto arrayType = as<IRArrayTypeBase>(getScalarizedValType(val));
            SLANG_RELEASE_ASSERT(arrayType);
            return ScalarizedVal::address(builder->emitElementAddress(
                builder->getPtrType(arrayType->getElementType()),
                val.irValue,
                indexVal));
        }
    case ScalarizedVal::Flavor::value:
        {
            auto arrayType = as<IRArrayTypeBase>(val.irValue->getDataType());
            SLANG_RELEASE_ASSERT(arrayType);
            return ScalarizedVal::value(
                builder->emitElementExtract(arrayType->getElementType(), val.irValue, indexVal));
        }
    case ScalarizedVal::Flavor::tuple:
        {
            auto inputTuple = val.impl.as<ScalarizedTupleValImpl>();
            RefPtr<ScalarizedTupleValImpl> resultTuple = new ScalarizedTupleValImpl();
            resultTuple->isElementArray = inputTuple->isElementArray;
            for (auto e : inputTuple->elements)
            {
                ScalarizedTupleValImpl::Element resultElement = e;
                resultElement.val = getSubscriptValThroughOuterArray(builder, e.val, indexVal);
                resultTuple->elements.add(resultElement);
            }
            if (inputTuple->isElementArray)
            {
                // The element vals kept the user-array element shape and
                // dropped the indexed enclosing dimension, so the result
                // type is rebuilt from them: the array of the subscripted
                // element type, with the user array's element count. The
                // unroll produces one element val per array index, so an
                // element-array tuple always has at least one element. The
                // enclosing dimension is consumed by this subscript, so the
                // result answers user-element selects directly.
                SLANG_ASSERT(resultTuple->elements.getCount() != 0);
                resultTuple->enclosingDimPending = false;
                resultTuple->enclosingDimCount = nullptr;
                resultTuple->type = builder->getArrayType(
                    getScalarizedValType(resultTuple->elements[0].val),
                    as<IRArrayTypeBase>(inputTuple->type)->getElementCount());
            }
            else
            {
                // A struct tuple's fields are each arrayed over the indexed
                // dimension, so the result type is the tuple's own type with
                // that outer layer peeled.
                resultTuple->type = getArrayElementTypeOfVal(val);
            }
            return ScalarizedVal::tuple(resultTuple);
        }
    case ScalarizedVal::Flavor::typeAdapter:
        {
            // Type adapters are only created for system-value leaves (whose
            // declared and stored types differ), and the unroll gate excludes
            // system-value-bearing aggregates from element-array tuples — so
            // this case serves *struct* tuples passing through (a geometry
            // input's system-value fields under the per-vertex dimension),
            // never the element-array content itself. Subscript the stored
            // leaf and re-wrap the result, mirroring getSubscriptVal's
            // typeAdapter case.
            auto inputAdapter = val.impl.as<ScalarizedTypeAdapterValImpl>();
            auto pretendType = getElementType(*builder, inputAdapter->pretendType);
            auto actualType = getElementType(*builder, inputAdapter->actualType);
            auto subscriptVal =
                getSubscriptValThroughOuterArray(builder, inputAdapter->val, indexVal);
            if (pretendType != actualType)
            {
                SLANG_ASSERT(pretendType);
                SLANG_ASSERT(actualType);
                RefPtr<ScalarizedTypeAdapterValImpl> resultAdapter =
                    new ScalarizedTypeAdapterValImpl();
                resultAdapter->pretendType = pretendType;
                resultAdapter->actualType = actualType;
                resultAdapter->val = subscriptVal;
                subscriptVal = ScalarizedVal::typeAdapter(resultAdapter);
            }
            return subscriptVal;
        }
    default:
        // `none`, `arrayIndex` (only built for system-value shared-global
        // leaves) and `fakeIndirection` never appear inside a value split
        // by this pass.
        SLANG_UNEXPECTED("unimplemented");
        UNREACHABLE_RETURN(ScalarizedVal());
    }
}

/// Selects one element of an element-array tuple: a user array that
/// legalization has unrolled into one element val per index.
///
/// This is the only operation that indexes the user array itself, and it is
/// called exclusively from sites with that intent: `materializeTupleValue`'s
/// per-element peel, the `GetElementPtr` case of `tryReplaceUsesOfStageInput`,
/// and the `GetElementPtr` case of the mesh-output rewrite (which differs in
/// that the tuple's leaves are pointers re-wrapped as values by
/// `getPtrToVal`). Every other subscript of an element-array tuple addresses
/// an arrayed dimension *enclosing* the user array (a per-vertex or
/// control-point index) and goes through `getSubscriptValThroughOuterArray`
/// instead. The two intents are kept as distinct entry points because they
/// cannot be told apart by comparing types: array types are hash-consed, so
/// an enclosing `Array<Nested, N>` and a user `Nested[N]` with equal counts
/// are the same `IRType*`.
///
/// The elements are separate variables, so a runtime index cannot select one
/// directly; materialize the conceptual array into a local and index that
/// instead.
static ScalarizedVal selectElementOfElementArray(
    IRBuilder* builder,
    ScalarizedVal const& val,
    IRInst* indexVal)
{
    auto tupleVal = as<ScalarizedTupleValImpl>(val.impl);
    SLANG_ASSERT(tupleVal && tupleVal->isElementArray);
    auto arrayType = as<IRArrayTypeBase>(tupleVal->type);
    SLANG_RELEASE_ASSERT(arrayType);

    if (auto constantIndex = as<IRIntLit>(indexVal))
    {
        auto index = constantIndex->getValue();
        SLANG_RELEASE_ASSERT(index >= 0 && index < (IRIntegerValue)tupleVal->elements.getCount());
        return tupleVal->elements[Index(index)].val;
    }
    auto materialized = materializeTupleValue(builder, val);
    auto localArray = builder->emitVar(materialized->getDataType());
    builder->emitStore(localArray, materialized);
    return getSubscriptVal(
        builder,
        arrayType->getElementType(),
        ScalarizedVal::address(localArray),
        indexVal);
}

ScalarizedVal getSubscriptVal(
    IRBuilder* builder,
    IRType* elementType,
    ScalarizedVal val,
    IRInst* indexVal)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return ScalarizedVal();

    case ScalarizedVal::Flavor::value:
        return ScalarizedVal::value(
            builder->emitElementExtract(elementType, val.irValue, indexVal));

    case ScalarizedVal::Flavor::address:
        return ScalarizedVal::address(
            builder->emitElementAddress(builder->getPtrType(elementType), val.irValue, indexVal));

    case ScalarizedVal::Flavor::tuple:
        {
            auto inputTuple = val.impl.as<ScalarizedTupleValImpl>();

            if (inputTuple->isElementArray)
            {
                // A subscript reaching an element-array tuple through the
                // generic entry always addresses an arrayed dimension
                // *enclosing* the user array (a per-vertex or control-point
                // index from the struct-field recursion, the hull
                // control-point subscript, or a mesh output set): selecting
                // a user-array element goes through
                // `selectElementOfElementArray` by intent instead.
                return getSubscriptValThroughOuterArray(builder, val, indexVal);
            }

            RefPtr<ScalarizedTupleValImpl> resultTuple = new ScalarizedTupleValImpl();
            resultTuple->type = elementType;

            Index elementCount = inputTuple->elements.getCount();
            Index elementCounter = 0;

            auto structType = as<IRStructType>(elementType);
            for (auto field : structType->getFields())
            {
                auto tupleElementType = field->getFieldType();

                Index elementIndex = elementCounter++;

                SLANG_RELEASE_ASSERT(elementIndex < elementCount);
                auto inputElement = inputTuple->elements[elementIndex];

                ScalarizedTupleValImpl::Element resultElement;
                resultElement.key = inputElement.key;
                resultElement.val =
                    getSubscriptVal(builder, tupleElementType, inputElement.val, indexVal);

                resultTuple->elements.add(resultElement);
            }
            SLANG_RELEASE_ASSERT(elementCounter == elementCount);

            return ScalarizedVal::tuple(resultTuple);
        }
    case ScalarizedVal::Flavor::typeAdapter:
        {
            auto inputAdapter = val.impl.as<ScalarizedTypeAdapterValImpl>();
            auto pretendType = elementType;
            auto actualType = getElementType(*builder, inputAdapter->actualType);
            auto subscriptVal = getSubscriptVal(builder, actualType, inputAdapter->val, indexVal);
            if (pretendType != actualType)
            {
                SLANG_ASSERT(pretendType);
                SLANG_ASSERT(actualType);
                RefPtr<ScalarizedTypeAdapterValImpl> resultAdapter =
                    new ScalarizedTypeAdapterValImpl();
                resultAdapter->pretendType = pretendType;
                resultAdapter->actualType = actualType;
                resultAdapter->val = subscriptVal;
                subscriptVal = ScalarizedVal::typeAdapter(resultAdapter);
            }
            return subscriptVal;
        }
    case ScalarizedVal::Flavor::fakeIndirection:
        {
            auto fakeIndirectionInfo = val.impl.as<FakeIndirectionValImpl>();
            SLANG_UNEXPECTED("unimplemented");
        }

    default:
        SLANG_UNEXPECTED("unimplemented");
        UNREACHABLE_RETURN(ScalarizedVal());
    }
}

ScalarizedVal getSubscriptVal(
    IRBuilder* builder,
    IRType* elementType,
    ScalarizedVal val,
    UInt index)
{
    return getSubscriptVal(
        builder,
        elementType,
        val,
        builder->getIntValue(builder->getIntType(), index));
}

IRInst* materializeValue(IRBuilder* builder, ScalarizedVal const& val);

IRInst* materializeTupleValue(IRBuilder* builder, ScalarizedVal val)
{
    auto tupleVal = val.impl.as<ScalarizedTupleValImpl>();
    SLANG_ASSERT(tupleVal);

    Index elementCount = tupleVal->elements.getCount();
    auto type = tupleVal->type;

    if (tupleVal->isElementArray && tupleVal->enclosingDimPending)
    {
        // The tuple orders the element array outermost, but the
        // declared value (e.g. an `InputPatch<NestedArr, 3>` parameter)
        // orders the enclosing per-vertex dimension outermost. Assemble one
        // user-ordered slab per enclosing-dimension index — each a pass-
        // through subscript that consumes the enclosing dimension — so the
        // result matches the declared type. The enclosing count is the one
        // recorded at creation: for nested user arrays the element full type
        // carries the inner user dimensions outside the enclosing one, so it
        // cannot be re-derived from `type` here.
        auto userArrayType = as<IRArrayTypeBase>(type);
        SLANG_RELEASE_ASSERT(userArrayType);
        auto enclosingCount = tupleVal->enclosingDimCount;
        SLANG_RELEASE_ASSERT(enclosingCount);
        UInt encCount = (UInt)getIntVal(enclosingCount);

        List<IRInst*> slabVals;
        IRType* slabType = nullptr;
        for (UInt vv = 0; vv < encCount; ++vv)
        {
            auto slabPseudoVal = getSubscriptValThroughOuterArray(
                builder,
                val,
                builder->getIntValue(builder->getIntType(), vv));
            if (vv == 0)
                slabType = getScalarizedValType(slabPseudoVal);
            slabVals.add(materializeTupleValue(builder, slabPseudoVal));
        }
        return builder->emitMakeArray(
            builder->getArrayType(slabType, enclosingCount),
            slabVals.getCount(),
            slabVals.getBuffer());
    }

    if (auto arrayType = as<IRArrayType>(type))
    {
        // The tuple represent an array, which means that the
        // individual elements are expected to yield arrays as well.
        //
        // We will extract a value for each array element, and
        // then use these to construct our result.

        List<IRInst*> arrayElementVals;
        UInt arrayElementCount = (UInt)getIntVal(arrayType->getElementCount());

        for (UInt ii = 0; ii < arrayElementCount; ++ii)
        {
            // An element-array tuple is peeled by selecting each user-array
            // element directly; routing through `getSubscriptVal` would pass
            // the index through to an enclosing dimension instead.
            auto arrayElementPseudoVal =
                tupleVal->isElementArray
                    ? selectElementOfElementArray(
                          builder,
                          val,
                          builder->getIntValue(builder->getIntType(), ii))
                    : getSubscriptVal(builder, arrayType->getElementType(), val, ii);

            auto arrayElementVal = materializeValue(builder, arrayElementPseudoVal);

            arrayElementVals.add(arrayElementVal);
        }

        return builder->emitMakeArray(
            arrayType,
            arrayElementVals.getCount(),
            arrayElementVals.getBuffer());
    }
    else
    {
        // The tuple represents a value of some aggregate type,
        // so we can simply materialize the elements and then
        // construct a value of that type.
        //
        SLANG_RELEASE_ASSERT(as<IRStructType>(type));

        List<IRInst*> elementVals;
        for (Index ee = 0; ee < elementCount; ++ee)
        {
            auto elementVal = materializeValue(builder, tupleVal->elements[ee].val);
            elementVals.add(elementVal);
        }

        return builder->emitMakeStruct(
            tupleVal->type,
            elementVals.getCount(),
            elementVals.getBuffer());
    }
}

IRInst* materializeValue(IRBuilder* builder, ScalarizedVal const& val)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return builder->getVoidValue();

    case ScalarizedVal::Flavor::value:
        return val.irValue;

    case ScalarizedVal::Flavor::address:
        {
            auto loadInst = builder->emitLoad(val.irValue);
            return loadInst;
        }
        break;

    case ScalarizedVal::Flavor::arrayIndex:
        {
            auto impl = as<ScalarizedArrayIndexValImpl>(val.impl);
            auto elementVal =
                getSubscriptVal(builder, impl->elementType, impl->arrayVal, impl->index);
            return materializeValue(builder, elementVal);
        }
    case ScalarizedVal::Flavor::tuple:
        {
            // auto tupleVal = as<ScalarizedTupleValImpl>(val.impl);
            return materializeTupleValue(builder, val);
        }
        break;

    case ScalarizedVal::Flavor::typeAdapter:
        {
            // Somebody is trying to use a value where its actual type
            // doesn't match the type it pretends to have. To make this
            // work we need to adapt the type from its actual type over
            // to its pretend type.
            auto typeAdapter = as<ScalarizedTypeAdapterValImpl>(val.impl);
            auto materializedInner = materializeValue(builder, typeAdapter->val);
            return convertMaterializedValue(
                builder,
                materializedInner,
                typeAdapter->pretendType,
                typeAdapter->actualType);
        }
        break;

    default:
        SLANG_UNEXPECTED("unimplemented");
        break;
    }
}

ScalarizedVal getPtrToVal(IRBuilder* builder, ScalarizedVal val)
{
    // Our task is to create a value that represents a pointer
    // to the input `val`.

    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return ScalarizedVal();

        // The easy case is when the input `val` is using the
        // `ScalarizedVal::Flavor::address` case, since in that
        // case it holds an IR pointer that already *is* a pointer
        // to the logical `val`, and we just need to re-wrap it
        // as a `ScalarizedVal::Flavor::value` instead.
        //
    case ScalarizedVal::Flavor::address:
        return ScalarizedVal::value(val.irValue);

        // As a fallback for cases where we don't have a more
        // precise way to represent the conceptual value, we
        // wrap things up using the "fake indirection" case,
        //
    default:
        {
            auto impl = new FakeIndirectionValImpl();
            impl->targetVal = val;

            return ScalarizedVal::fakeIndirection(impl);
        }
        break;

    case ScalarizedVal::Flavor::typeAdapter:
        {
            // The `typeAdapter` representation is intentionally
            // flexible about whether the value it wraps represents
            // the actual value being adapted, or a pointer to it,
            // so we can take advantage of that flexibility to
            // take the address of whatever is under there, and
            // then wrap the result back up.
            //
            auto inputAdapterInfo = as<ScalarizedTypeAdapterValImpl>(val.impl);
            SLANG_ASSERT(inputAdapterInfo->pretendType);
            SLANG_ASSERT(inputAdapterInfo->actualType);

            auto outputAdapterInfo = new ScalarizedTypeAdapterValImpl();

            outputAdapterInfo->val = getPtrToVal(builder, inputAdapterInfo->val);
            outputAdapterInfo->pretendType = builder->getPtrType(inputAdapterInfo->pretendType);
            outputAdapterInfo->actualType = builder->getPtrType(inputAdapterInfo->actualType);

            return ScalarizedVal::typeAdapter(outputAdapterInfo);
        }

    case ScalarizedVal::Flavor::tuple:
        {
            // If the legalized value is encoded as a tuple of values,
            // then we simply want to walk through the elements and
            // get a pointer to each, to re-assemble a new tuple.
            //
            // The tuple's representation metadata — `type`,
            // `isElementArray`, `enclosingDimPending` and
            // `enclosingDimCount` — describes the value the tuple
            // represents, which taking the address of each leaf does not
            // change, so it all carries over to the rebuilt tuple; the
            // dispatch in `assign`/`getSubscriptVal`/`extractField` keys off
            // it.
            //
            auto inputTupleValInfo = as<ScalarizedTupleValImpl>(val.impl);
            Index elementCount = inputTupleValInfo->elements.getCount();

            auto outputTupleValInfo = new ScalarizedTupleValImpl();
            outputTupleValInfo->type = inputTupleValInfo->type;
            outputTupleValInfo->isElementArray = inputTupleValInfo->isElementArray;
            outputTupleValInfo->enclosingDimPending = inputTupleValInfo->enclosingDimPending;
            outputTupleValInfo->enclosingDimCount = inputTupleValInfo->enclosingDimCount;
            for (Index ee = 0; ee < elementCount; ++ee)
            {
                auto inputElement = inputTupleValInfo->elements[ee];

                ScalarizedTupleValImpl::Element outputElement;
                outputElement.key = inputElement.key;
                outputElement.val = getPtrToVal(builder, inputElement.val);

                outputTupleValInfo->elements.add(outputElement);
            }
            return ScalarizedVal::tuple(outputTupleValInfo);
        }
        break;
    }
}

ScalarizedVal dereferenceVal(IRBuilder* builder, ScalarizedVal ptr)
{
    // Our goal is to take the input `ptr` and form a new
    // `ScalarizedVal` that represents whatever it points to.
    //
    // Note that forming a value to represent the pointed-to
    // location is not the same thing as performing any kind
    // of access to that location. We can't simply emit a
    // load instruction here.

    switch (ptr.flavor)
    {
    case ScalarizedVal::Flavor::none:
        return ScalarizedVal();

        // One easy case is when the input pointer is directly
        // represented as an IR instruction, since we can then
        // use that same instruction to encode a `ScalarizedVal`
        // representing the memory at that address.
        //
    case ScalarizedVal::Flavor::value:
        return ScalarizedVal::address(ptr.irValue);

        // Another easy case is when the input represents a
        // "fake" indirection, because then it is simply wrapping
        // the value that would result from dereferencing it.
    case ScalarizedVal::Flavor::fakeIndirection:
        {
            auto fakePtrInfo = as<FakeIndirectionValImpl>(ptr.impl);
            return fakePtrInfo->targetVal;
        }

    case ScalarizedVal::Flavor::tuple:
        {
            // If the pointer value is encoded as a tuple of values,
            // then we simply want to walk through the elements and
            // dereference to each, to re-assemble a new tuple.
            //
            // The tuple's representation metadata — `type`,
            // `isElementArray`, `enclosingDimPending` and
            // `enclosingDimCount` — describes the represented value, which
            // dereferencing the leaves does not change, so it all carries
            // over (mirroring getPtrToVal).
            //
            auto ptrTupleInfo = as<ScalarizedTupleValImpl>(ptr.impl);
            Index elementCount = ptrTupleInfo->elements.getCount();

            auto valTupleInfo = new ScalarizedTupleValImpl();
            valTupleInfo->type = ptrTupleInfo->type;
            valTupleInfo->isElementArray = ptrTupleInfo->isElementArray;
            valTupleInfo->enclosingDimPending = ptrTupleInfo->enclosingDimPending;
            valTupleInfo->enclosingDimCount = ptrTupleInfo->enclosingDimCount;
            for (Index ee = 0; ee < elementCount; ++ee)
            {
                auto ptrTupleElement = ptrTupleInfo->elements[ee];

                ScalarizedTupleValImpl::Element valTupleElement;
                valTupleElement.key = ptrTupleElement.key;
                valTupleElement.val = dereferenceVal(builder, ptrTupleElement.val);

                valTupleInfo->elements.add(valTupleElement);
            }
            return ScalarizedVal::tuple(valTupleInfo);
        }
        break;

    case ScalarizedVal::Flavor::typeAdapter:
        {
            auto ptrAdapterInfo = as<ScalarizedTypeAdapterValImpl>(ptr.impl);

            auto valAdapterInfo = new ScalarizedTypeAdapterValImpl();

            valAdapterInfo->val = dereferenceVal(builder, ptrAdapterInfo->val);
            valAdapterInfo->pretendType = tryGetPointedToType(builder, ptrAdapterInfo->pretendType);
            valAdapterInfo->actualType = tryGetPointedToType(builder, ptrAdapterInfo->actualType);

            return ScalarizedVal::typeAdapter(valAdapterInfo);
        }

    default:
        SLANG_UNEXPECTED("unimplemented");
        break;
    }
}

void handleSingleParam(
    GLSLLegalizationContext* context,
    IRFunc* func,
    IRParam* pp,
    IRVarLayout* paramLayout)
{
    auto builder = context->getBuilder();
    auto paramType = pp->getDataType();

    // The parameter might be either an `in` parameter,
    // or an `out` or `in out` parameter, and in those
    // latter cases its IR-level type will include a
    // wrapping "pointer-like" type (e.g., `Out<Float>`
    // instead of just `Float`).
    //
    // Because global shader parameters are read-only
    // in the same way function types are, we can take
    // care of that detail here just by allocating a
    // global shader parameter with exactly the type
    // of the original function parameter.
    //
    auto globalParam = addGlobalParam(builder->getModule(), paramType);
    builder->addLayoutDecoration(globalParam, paramLayout);
    if (auto nameDecor = pp->findDecoration<IRNameHintDecoration>())
        builder->addNameHintDecoration(globalParam, nameDecor->getName());
    moveValueBefore(globalParam, builder->getFunc());
    pp->replaceUsesWith(globalParam);

    // Because linkage between ray-tracing shaders is
    // based on the type of incoming/outgoing payload
    // and attribute parameters, it would be an error to
    // eliminate the global parameter *even if* it is
    // not actually used inside the entry point.
    //
    // We attach a decoration to the entry point that
    // makes note of the dependency, so that steps
    // like dead code elimination cannot get rid of
    // the parameter.
    //
    // TODO: We could consider using a structure like
    // this for *all* of the entry point parameters
    // that get moved to the global scope, since SPIR-V
    // ends up requiring such information on an `OpEntryPoint`.
    //
    // As a further alternative, we could decide to
    // keep entry point varying input/outtput attached
    // to the parameter list through all of the Slang IR
    // steps, and only declare it as global variables at
    // the last minute when emitting a GLSL `main` or
    // SPIR-V for an entry point.
    //
    builder->addDependsOnDecoration(func, globalParam);
}

static void consolidateParameters(GLSLLegalizationContext* context, List<IRParam*>& params)
{
    auto builder = context->getBuilder();

    // Create a struct type to hold all parameters
    IRInst* consolidatedVar = nullptr;
    auto structType = builder->createStructType();

    // Inside the structure, add fields for each parameter
    for (auto _param : params)
    {
        auto _paramType = _param->getDataType();
        IRType* valueType = _paramType;

        if (as<IROutParamTypeBase>(_paramType))
            valueType = as<IROutParamTypeBase>(_paramType)->getValueType();

        auto key = builder->createStructKey();
        if (auto nameDecor = _param->findDecoration<IRNameHintDecoration>())
            builder->addNameHintDecoration(key, nameDecor->getName());
        auto field = builder->createStructField(structType, key, valueType);
        field->removeFromParent();
        field->insertAtEnd(structType);
    }

    // Create a global variable to hold the consolidated struct
    consolidatedVar = builder->createGlobalVar(structType);
    auto ptrType = builder->getPtrType(structType, AddressSpace::IncomingRayPayload);
    consolidatedVar->setFullType(ptrType);
    consolidatedVar->moveToEnd();

    // Add the ray payload decoration and assign location 0.
    builder->addVulkanRayPayloadDecoration(consolidatedVar, 0);

    // Replace each parameter with a field in the consolidated struct
    for (Index i = 0; i < params.getCount(); ++i)
    {
        auto _param = params[i];

        // Find the i-th field
        IRStructField* targetField = nullptr;
        Index fieldIndex = 0;
        for (auto field : structType->getFields())
        {
            if (fieldIndex == i)
            {
                targetField = field;
                break;
            }
            fieldIndex++;
        }
        SLANG_ASSERT(targetField);

        // Create the field address with the correct type
        auto _paramType = _param->getDataType();
        auto fieldType = targetField->getFieldType();

        // If the parameter is an out/inout type, we need to create a pointer type
        IRType* fieldPtrType = nullptr;
        if (as<IROutParamType>(_paramType))
        {
            fieldPtrType = builder->getPtrType(kIROp_OutParamType, fieldType);
        }
        else if (as<IRBorrowInOutParamType>(_paramType))
        {
            fieldPtrType = builder->getPtrType(kIROp_BorrowInOutParamType, fieldType);
        }

        auto fieldAddr =
            builder->emitFieldAddress(fieldPtrType, consolidatedVar, targetField->getKey());

        // Replace parameter uses with field address
        _param->replaceUsesWith(fieldAddr);
        _param->removeAndDeallocate();
    }
}

// Consolidate ray tracing parameters for an entry point function
void consolidateRayTracingParameters(GLSLLegalizationContext* context, IRFunc* func)
{
    auto builder = context->getBuilder();
    auto firstBlock = func->getFirstBlock();
    if (!firstBlock)
        return;

    // Collect all out/inout parameters that need to be consolidated
    List<IRParam*> outParams;
    List<IRParam*> params;

    for (auto param = firstBlock->getFirstParam(); param; param = param->getNextParam())
    {
        auto paramLayout = findVarLayout(param);
        if (!isVaryingParameter(paramLayout))
            continue;
        builder->setInsertBefore(firstBlock->getFirstOrdinaryInst());
        if (as<IROutParamType>(param->getDataType()) ||
            as<IRBorrowInOutParamType>(param->getDataType()))
        {
            outParams.add(param);
        }
        params.add(param);
    }

    // We don't need consolidation here.
    if (outParams.getCount() <= 1)
    {
        for (auto param : params)
        {
            auto paramLayoutDecoration = param->findDecoration<IRLayoutDecoration>();
            auto paramLayout = as<IRVarLayout>(paramLayoutDecoration->getLayout());
            handleSingleParam(context, func, param, paramLayout);
        }
        return;
    }
    else
    {
        // We need consolidation here, but before that, handle parameters other than inout/out.
        for (auto param : params)
        {
            if (outParams.contains(param))
            {
                continue;
            }
            auto paramLayoutDecoration = param->findDecoration<IRLayoutDecoration>();
            auto paramLayout = as<IRVarLayout>(paramLayoutDecoration->getLayout());
            handleSingleParam(context, func, param, paramLayout);
        }

        // Now, consolidate the inout/out parameters
        consolidateParameters(context, outParams);
    }
}

static void legalizeMeshPayloadInputParam(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRParam* pp)
{
    auto builder = context->getBuilder();
    auto stage = context->getStage();
    SLANG_ASSERT(
        stage == Stage::Mesh && "legalizing mesh payload input, but we're not a mesh shader");
    IRBuilderInsertLocScope locScope{builder};
    builder->setInsertInto(builder->getModule());

    const auto ptrType = cast<IRPtrTypeBase>(pp->getDataType());
    const auto g =
        builder->createGlobalVar(ptrType->getValueType(), AddressSpace::TaskPayloadWorkgroup);
    g->setFullType(builder->getRateQualifiedType(builder->getGroupSharedRate(), g->getFullType()));
    // moveValueBefore(g, builder->getFunc());
    if (auto nameDecor = pp->findDecoration<IRNameHintDecoration>())
        builder->addNameHintDecoration(g, nameDecor->getName());
    pp->replaceUsesWith(g);
    struct MeshPayloadInputSpecializationCondition : FunctionCallSpecializeCondition
    {
        bool doesParamWantSpecialization(IRParam*, IRInst* arg, IRCall* /*call*/)
        {
            return arg == g;
        }
        IRInst* g;
    } condition;
    condition.g = g;
    specializeFunctionCalls(codeGenContext, builder->getModule(), &condition);
}

static void legalizePatchParam(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRFunc* func,
    IRParam* pp,
    IRVarLayout* paramLayout,
    IRHLSLPatchType* patchType)
{
    auto builder = context->getBuilder();
    auto elementType = patchType->getElementType();
    auto elementCount = patchType->getElementCount();
    auto arrayType = builder->getArrayType(elementType, elementCount);

    auto globalPatchVal = createGLSLGlobalVaryings(
        context,
        codeGenContext,
        builder,
        arrayType,
        paramLayout,
        LayoutResourceKind::VaryingInput,
        Stage::Hull, // Doesn't matter whether we are in Hull or Domain shader.
                     // isPerVertexArrayDimension relies on this hardcoded
                     // stage: it recognizes the patch dimension it produces
                     // by (Hull, VaryingInput, no declarator); passing the
                     // real stage through would silently reclassify domain
                     // patch inputs.
        pp);

    builder->setInsertBefore(func->getFirstBlock()->getFirstOrdinaryInst());
    auto materializedVal = materializeValue(builder, globalPatchVal);
    pp->transferDecorationsTo(materializedVal);
    pp->replaceUsesWith(materializedVal);
}

/// Replace all uses of an instruction that represents all or part of
/// a value of a mesh-shader output type with the legalized representation
/// of that value.
///
static void replaceAllUsesOfMeshOutputValWithLegalizedVal(
    GLSLLegalizationContext* context,
    IRInst* instToReplace,
    ScalarizedVal const& replacement)
{
    auto builder = context->getBuilder();

    // If the replacement value is itself just a single instruction,
    // then we can make use of the general-purpose `replaceUsesWith()`
    // machinery.
    //
    if (replacement.flavor == ScalarizedVal::Flavor::value)
    {
        instToReplace->replaceUsesWith(replacement.irValue);
        instToReplace->removeAndDeallocate();
        return;
    }

    // If we have not yet reached a leaf in the representation of
    // the scalarized value, then we will traverse further into
    // the chain of uses, by looking at use sites for `instToReplace`.
    //
    // The expectation is that we can recursively replace each of
    // the instructions that uses `instToReplace`, after which it
    // will have no uses and can be safely removed and discarded.
    //
    traverseUsers(
        instToReplace,
        [&](IRInst* user)
        {
            // Any additional instructions that we insert as part
            // of this process should get inserted at the site
            // of the use itself.
            //
            IRBuilderInsertLocScope locScope{builder};
            builder->setInsertBefore(user);

            // The obvious cases that need translation are those
            // where the original code was using the subscript
            // accessors on the mesh output type, which translate
            // into the `IRMeshOutput{Set|Ref}` instructions.
            //
            if (auto setElementInst = as<IRMeshOutputSet>(user))
            {
                SLANG_ASSERT(instToReplace == setElementInst->getBase());

                // The case where code is just trying to write an element
                // into the mesh output is the simplest.
                //
                // Because the `setElementInst` is logically writing to a single element of
                // `instToReplace`, we need to form a (legalized) value that represents
                // the corresponding element of `replacement` and then write to *that* instead.
                //
                // The `ScalarizedVal` infrastructure provides the `getSubscriptVal()`
                // helper to do exactly that, and we can read the information it requires
                // directly off of the operands of the `setElementInst`.
                //
                auto srcElementVal = setElementInst->getElementValue();
                auto elementType = srcElementVal->getDataType();
                auto elementIndex = setElementInst->getIndex();

                // The base operand of the `setElementInst` is passed by-reference,
                // since it represents a `this` parameter of a non-copyable type.
                // As such, the matching `replacement` we have currently represents
                // a pointer to the mesh output, so we need to dereference it to get
                // something that correctly represents the value of the mesh output,
                // and then only after that does it make sense to subscript into it
                // and access a particular element.
                //
                auto replacementDstVal = dereferenceVal(builder, replacement);
                auto replacementDstElementVal =
                    getSubscriptVal(builder, elementType, replacementDstVal, elementIndex);

                // Once we've formed the replacement value for the destination of
                // the operation, we can simply use the `assign()` helper that is
                // part of the `ScalarizedVal` machinery to do the rest.
                //
                assign(builder, replacementDstElementVal, ScalarizedVal::value(srcElementVal));
                setElementInst->removeAndDeallocate();
            }
            else if (auto refElementInst = as<IRMeshOutputRef>(user))
            {
                SLANG_ASSERT(instToReplace == refElementInst->getBase());

                // The case for forming a reference to an element of a value
                // with a mesh-output type is similar in spirit to the case
                // for setting an element, except that we will need to
                // make a recursive call to replace the subsequent uses of
                // the pointer value that gets returned.
                //
                auto elementPtrType = cast<IRPtrTypeBase>(refElementInst->getDataType());
                auto elementType = elementPtrType->getValueType();
                auto elementIndex = refElementInst->getIndex();


                auto replacementDstVal = dereferenceVal(builder, replacement);
                auto replacementElementVal =
                    getSubscriptVal(builder, elementType, replacementDstVal, elementIndex);

                // The `replacementElementVal` above represents the *value* of the element,
                // but the `refElementInst` represents a *pointer* to the element. We need
                // to resolve the difference in levels of indirection by conceptually
                // "taking the address" of the `replacementElementVal`.
                //
                auto replacementElementPtr = getPtrToVal(builder, replacementElementVal);

                replaceAllUsesOfMeshOutputValWithLegalizedVal(
                    context,
                    refElementInst,
                    replacementElementPtr);
            }
            //
            // The remaining cases are not particularlly specific to mesh outputs,
            // and their structure follows the same general pattern of using operations
            // on `ScalarizedVal` to form a suitable replacement for the `user` instruction.
            //
            else if (auto fieldPtr = as<IRFieldAddress>(user))
            {
                SLANG_ASSERT(instToReplace == fieldPtr->getBase());

                auto fieldKey = cast<IRStructKey>(fieldPtr->getField());
                auto replacementFieldPtr = extractField(builder, replacement, fieldKey);

                replaceAllUsesOfMeshOutputValWithLegalizedVal(
                    context,
                    fieldPtr,
                    replacementFieldPtr);
            }
            else if (auto elementPtr = as<IRGetElementPtr>(user))
            {
                SLANG_ASSERT(instToReplace == elementPtr->getBase());

                auto elementPtrType = cast<IRPtrTypeBase>(elementPtr->getDataType());
                auto elementType = elementPtrType->getValueType();
                auto elementIndex = elementPtr->getIndex();

                // A `GetElementPtr` on an element-array tuple selects one of
                // its elements (the mesh vertex/primitive index is consumed
                // by the `MeshOutputRef`/`MeshOutputSet` handling above), so
                // it takes the explicit element-select entry.
                // `enclosingDimPending` is still honored in case an enclosing
                // dimension has not been consumed yet.
                ScalarizedVal replacementElementPtr;
                if (auto tupleVal = as<ScalarizedTupleValImpl>(replacement.impl);
                    replacement.flavor == ScalarizedVal::Flavor::tuple && tupleVal->isElementArray)
                {
                    // A runtime index into a mesh output's element-array
                    // tuple would materialize the unrolled leaves — here raw
                    // pointers wrapped as values by getPtrToVal — into a
                    // function-local, so a write through it would never reach
                    // the output globals. Fail loudly instead of emitting
                    // invalid IR; per-index select chains are follow-up work
                    // for the mesh write path.
                    if (!as<IRIntLit>(elementIndex))
                        SLANG_UNEXPECTED("unimplemented");
                    replacementElementPtr =
                        tupleVal->enclosingDimPending
                            ? getSubscriptValThroughOuterArray(builder, replacement, elementIndex)
                            : selectElementOfElementArray(builder, replacement, elementIndex);
                }
                else
                {
                    replacementElementPtr =
                        getSubscriptVal(builder, elementType, replacement, elementIndex);
                }

                replaceAllUsesOfMeshOutputValWithLegalizedVal(
                    context,
                    elementPtr,
                    replacementElementPtr);
            }
            else if (auto store = as<IRStore>(user))
            {
                if (instToReplace == store->getPtr())
                {
                    auto srcVal = store->getVal();
                    auto replacementDstVal = dereferenceVal(builder, replacement);

                    assign(builder, replacementDstVal, ScalarizedVal::value(srcVal));
                }
                else
                {
                    SLANG_ASSERT(instToReplace == store->getVal());

                    auto dstPtr = store->getPtr();
                    assign(builder, ScalarizedVal::address(dstPtr), replacement);
                }
                store->removeAndDeallocate();
            }
            else if (const auto load = as<IRLoad>(user))
            {
                SLANG_ASSERT(instToReplace == load->getPtr());

                auto replacementSrcVal = dereferenceVal(builder, replacement);
                replaceAllUsesOfMeshOutputValWithLegalizedVal(context, load, replacementSrcVal);
            }
            else if (const auto swiz = as<IRSwizzledStore>(user); swiz)
            {
                SLANG_UNEXPECTED("Swizzled store to a non-address ScalarizedVal");
            }
            else if (auto call = as<IRCall>(user))
            {
                // We only expect to see this case when the instruction to
                // be replaced is one of the arguments to the call.
                //
                SLANG_ASSERT(instToReplace != call->getCallee());
                auto originalArg = instToReplace;

                // It only makes sense to pass part of a mesh output
                // as an argument for an `out` parameter, since the
                // output should be write-only. As such, we expect that
                // the argument value must represent a pointer.
                //
                auto argPtrType = as<IRPtrTypeBase>(originalArg->getDataType());
                if (!argPtrType)
                {
                    SLANG_UNEXPECTED("it appears a mesh-shader output parameter was passed into a "
                                     "call as by-value argument");
                    return;
                }
                auto argValType = argPtrType->getValueType();

                // We further assume (without actually validating it at this point)
                // that the corresponding parameter for this argument was an `out`
                // parameter, so it will be sufficient to pass in a pointer to
                // an uninitialized temporary (for the callee to initialize) and
                // then write the resulting value back to the `replacementArgVal`
                // at the end.
                //
                auto tmpVarPtr = builder->emitVar(argValType);
                auto operandCount = call->getOperandCount();
                for (UInt i = 0; i < operandCount; ++i)
                {
                    if (call->getOperand(i) != originalArg)
                        continue;

                    call->setOperand(i, tmpVarPtr);
                }

                // We will insert our write-back logic after the call:
                //
                builder->setInsertAfter(call);
                auto replacementArgVal = dereferenceVal(builder, replacement);
                auto tmpVarVal = ScalarizedVal::address(tmpVarPtr);
                assign(builder, replacementArgVal, tmpVarVal);
            }
            else
            {
                SLANG_UNEXPECTED("unhandled case for use of mesh output parameter in Slang IR");
            }
        });

    SLANG_ASSERT(!instToReplace->hasUses());
    instToReplace->removeAndDeallocate();
}

/// Replace all uses of an entry-point parameter that uses a mesh-shader
/// output type with the legalized value for that output.
///
/// This function assumes that the original entry-point parameter that represented
/// the mesh output has already been replaced with a global-scope parameter
/// given as `meshOutputGlobalParam`.
///
static void replaceAllUsesOfMeshOutputParamWithLegalizedVal(
    GLSLLegalizationContext* context,
    IRGlobalParam* meshOutputGlobalParam,
    ScalarizedVal const& replacement)
{
    // Because the mesh output types are declared to be non-copyable, they
    // will be passed into an entry point as a pointer-typed parameter.
    // That is, even if they are declared with no modifier and are thus
    // implicitly treated as `in`, they will be lowered to use `borrow in`.
    //
    if (!as<IRPtrTypeBase>(meshOutputGlobalParam->getDataType()))
    {
        SLANG_UNEXPECTED("expected mesh output parameter of entry point to use `borrow in` "
                         "parameter-passing mode");
        return;
    }
    //
    // As a result of the use of `borrow in` parameter-passing, the global
    // value that we are trying to replace will differ in the number of levels
    // of indirection from the replacement value (since it is a replacement
    // for the value the IR parameter points to). This means that we cannot
    // just re-use the `replaceAllUsesOfMeshOutputValWithLegalizedVal()`
    // function above.
    //
    auto replacementPtr = getPtrToVal(context->getBuilder(), replacement);
    replaceAllUsesOfMeshOutputValWithLegalizedVal(context, meshOutputGlobalParam, replacementPtr);
}

static void legalizeMeshOutputParam(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRFunc* func,
    IRParam* pp,
    IRVarLayout* paramLayout,
    IRMeshOutputType* meshOutputType)
{
    auto builder = context->getBuilder();
    auto stage = context->getStage();
    SLANG_ASSERT(stage == Stage::Mesh && "legalizing mesh output, but we're not a mesh shader");
    IRBuilderInsertLocScope locScope{builder};
    builder->setInsertInto(func);

    auto globalOutputVal = createGLSLGlobalVaryings(
        context,
        codeGenContext,
        builder,
        meshOutputType,
        paramLayout,
        LayoutResourceKind::VaryingOutput,
        stage,
        pp);

    switch (globalOutputVal.flavor)
    {
    case ScalarizedVal::Flavor::tuple:
        {
            auto v = as<ScalarizedTupleValImpl>(globalOutputVal.impl);

            // The loop's per-element extracts are dead for every tuple shape
            // — their results are discarded and extractField has no side
            // effects — and for an element-array tuple (an output array of
            // aggregates unrolled into one element val per index) the call is
            // additionally rejected: such elements have null keys, and
            // key-based lookup on them is a contract violation. Skip it
            // outright there.
            if (v->isElementArray)
                break;

            Index elementCount = v->elements.getCount();
            for (Index ee = 0; ee < elementCount; ++ee)
            {
                auto e = v->elements[ee];
                auto leftElementVal = extractField(builder, globalOutputVal, ee, e.key);
            }
        }
        break;
    case ScalarizedVal::Flavor::value:
    case ScalarizedVal::Flavor::address:
    case ScalarizedVal::Flavor::typeAdapter:
    case ScalarizedVal::Flavor::none:
        break;
    }

    //
    // Introduce a global parameter to drive the specialization machinery
    //
    // It would potentially be nicer to orthogonalize the SOA-ization
    // and the entry point parameter legalization, however this isn't
    // possible in the general case as we need to know which members
    // map to builtin values and which to user defined varyings;
    // information which is only readily available given the entry
    // point.
    // The AOS handling of builtins is a quirk specific to GLSL and
    // once we've moved to a SPIR-V direct backend we can neaten this
    // up.
    //
    // TODO(tfoley): This is a deeply unfortunate approach to solving
    // the problem, since it mixes up what this pass is supposed to be
    // doing (translating the parameter input/output signature of an
    // entry point in order to legalize it) with other kinds of global
    // transformations (specializing call sites that use one of the
    // entry-point parameters and potentially causing cascading specialization
    // deeper into the call graph).
    //
    auto placeholderGlobalParam = addGlobalParam(builder->getModule(), pp->getFullType());
    moveValueBefore(placeholderGlobalParam, builder->getFunc());
    if (auto nameDecor = pp->findDecoration<IRNameHintDecoration>())
        builder->addNameHintDecoration(placeholderGlobalParam, nameDecor->getName());
    pp->replaceUsesWith(placeholderGlobalParam);
    // pp is only removed later on, so sadly we have to keep it around for now
    struct MeshOutputSpecializationCondition : FunctionCallSpecializeCondition
    {
        bool doesParamWantSpecialization(IRParam*, IRInst* arg, IRCall* /*call*/)
        {
            return arg == placeholderGlobalParam;
        }
        IRInst* placeholderGlobalParam;
    } condition;
    condition.placeholderGlobalParam = placeholderGlobalParam;
    specializeFunctionCalls(codeGenContext, builder->getModule(), &condition);

    //
    // Remove this global by making all writes actually write to the
    // newly introduced out variables.
    //
    // Sadly it's not as simple as just using this file's `assign` function as
    // the writes may only be writing to parts of the output struct, or may not
    // be writes at all (i.e. being passed as an out paramter).
    //
    replaceAllUsesOfMeshOutputParamWithLegalizedVal(
        context,
        placeholderGlobalParam,
        globalOutputVal);

    //
    // GLSL requires that builtins are written to a block named
    // gl_MeshVerticesEXT or gl_MeshPrimitivesEXT. Once we've done the
    // specialization above, we can fix this.
    //
    // This part is split into a separate step so as not to infect
    // ScalarizedVal and also so it can be excised easily when moving
    // to a SPIR-V direct.
    //
    // It's tempting to move this into a separate IR pass which looks for
    // global mesh output params and coalesces them, however the precise
    // definitions of gl_MeshPerVertexEXT can differ depending on the entry
    // point, consider sizing the gl_ClipDistance array for different number of
    // clip planes used by different entry points.
    //
    // We are allowed to redeclare these with just the necessary subset of
    // members.
    //
    // out gl_MeshPerVertexEXT {
    //   vec4  gl_Position;
    //   float gl_PointSize;
    //   float gl_ClipDistance[];
    //   float gl_CullDistance[];
    // } gl_MeshVerticesEXT[];
    //
    // perprimitiveEXT out gl_MeshPerPrimitiveEXT {
    //   int  gl_PrimitiveID;
    //   int  gl_Layer;
    //   int  gl_ViewportIndex;
    //   bool gl_CullPrimitiveEXT;
    //   int  gl_PrimitiveShadingRateEXT;
    // } gl_MeshPrimitivesEXT[];
    //

    // First, collect the subset of outputs being used
    if (!isSPIRV(codeGenContext->getTargetFormat()))
    {
        auto isMeshOutputBuiltin = [](IRInst* g)
        {
            if (const auto s = composeGetters<IRStringLit>(
                    g,
                    &IRInst::findDecoration<IRImportDecoration>,
                    &IRImportDecoration::getMangledNameOperand))
            {
                const auto n = s->getStringSlice();
                if (n == "gl_Position" || n == "gl_PointSize" || n == "gl_ClipDistance" ||
                    n == "gl_CullDistance" || n == "gl_PrimitiveID" || n == "gl_Layer" ||
                    n == "gl_ViewportIndex" || n == "gl_CullPrimitiveEXT" ||
                    n == "gl_PrimitiveShadingRateEXT")
                {
                    return s;
                }
            }
            return (IRStringLit*)nullptr;
        };
        auto leaves = globalOutputVal.leafAddresses();
        struct BuiltinOutputInfo
        {
            IRInst* param;
            IRStringLit* nameDecoration;
            IRType* type;
            IRStructKey* key;
        };
        List<BuiltinOutputInfo> builtins;
        for (auto leaf : leaves)
        {
            if (auto decoration = isMeshOutputBuiltin(leaf))
            {
                builtins.add({leaf, decoration, nullptr, nullptr});
            }
        }
        if (builtins.getCount() == 0)
        {
            return;
        }
        const auto _locScope = IRBuilderInsertLocScope{builder};
        builder->setInsertBefore(func);
        auto meshOutputBlockType = builder->createStructType();
        {
            const auto _locScope2 = IRBuilderInsertLocScope{builder};
            builder->setInsertInto(meshOutputBlockType);
            for (auto& builtin : builtins)
            {
                auto t = composeGetters<IRType>(
                    builtin.param,
                    &IRInst::getFullType,
                    &IROutParamTypeBase::getValueType,
                    &IRArrayTypeBase::getElementType);
                auto key = builder->createStructKey();
                auto n = builtin.nameDecoration->getStringSlice();
                builder->addImportDecoration(key, n);
                builder->createStructField(meshOutputBlockType, key, t);
                builtin.type = t;
                builtin.key = key;
            }
        }

        // No emitter actually handles GLSLOutputParameterGroupTypes, this isn't a
        // problem as it's used as an intrinsic.
        // GLSL does permit redeclaring these particular ones, so it might be nice to
        // add a linkage decoration instead of it being an intrinsic in the event
        // that we start outputting the linkage decoration instead of it being an
        // intrinsic in the event that we start outputting these.
        auto blockParamType = builder->getGLSLOutputParameterGroupType(
            builder->getArrayType(meshOutputBlockType, meshOutputType->getMaxElementCount()));
        auto blockParam = builder->createGlobalParam(blockParamType);
        bool isPerPrimitive = as<IRPrimitivesType>(meshOutputType);
        auto typeName = isPerPrimitive ? "gl_MeshPerPrimitiveEXT" : "gl_MeshPerVertexEXT";
        auto arrayName = isPerPrimitive ? "gl_MeshPrimitivesEXT" : "gl_MeshVerticesEXT";
        builder->addTargetIntrinsicDecoration(
            meshOutputBlockType,
            CapabilitySet(CapabilityName::glsl),
            UnownedStringSlice(typeName));
        builder->addImportDecoration(blockParam, UnownedStringSlice(arrayName));
        if (isPerPrimitive)
        {
            builder->addDecoration(blockParam, kIROp_GLSLPrimitivesRateDecoration);
        }
        // // While this is probably a correct thing to do, LRK::VaryingOutput
        // // isn't really used for redeclaraion of builtin outputs, and assumes
        // // that it's got a layout location, the correct fix might be to add
        // // LRK::BuiltinVaryingOutput, but that would be polluting LRK for no
        // // real gain.
        // //
        // IRVarLayout::Builder varLayoutBuilder{builder, IRTypeLayout::Builder{builder}.build()};
        // varLayoutBuilder.findOrAddResourceInfo(LayoutResourceKind::VaryingOutput);
        // varLayoutBuilder.setStage(Stage::Mesh);
        // builder->addLayoutDecoration(blockParam, varLayoutBuilder.build());

        for (auto builtin : builtins)
        {
            traverseUsers(
                builtin.param,
                [&](IRInst* u)
                {
                    IRBuilderInsertLocScope locScope{builder};
                    builder->setInsertBefore(u);
                    IRInst* index;
                    if (const auto p = as<IRGetElementPtr>(u))
                        index = p->getIndex();
                    else if (const auto m = as<IRMeshOutputRef>(u))
                        index = m->getIndex();
                    else
                        SLANG_UNEXPECTED("Illegal use of mesh output parameter");
                    auto e = builder->emitElementAddress(
                        builder->getPtrType(meshOutputBlockType),
                        blockParam,
                        index);
                    auto a = builder->emitFieldAddress(
                        builder->getPtrType(builtin.type),
                        e,
                        builtin.key);
                    u->replaceUsesWith(a);
                });
        }
    }

    SLANG_ASSERT(!placeholderGlobalParam->hasUses());
    placeholderGlobalParam->removeAndDeallocate();
}

IRInst* getOrCreatePerVertexInputArray(GLSLLegalizationContext* context, IRInst* inputVertexAttr)
{
    IRInst* arrayInst = nullptr;
    if (context->mapVertexInputToPerVertexArray.tryGetValue(inputVertexAttr, arrayInst))
        return arrayInst;
    IRBuilder builder(inputVertexAttr);
    builder.setInsertBefore(inputVertexAttr);
    auto arrayType = builder.getArrayType(
        tryGetPointedToType(&builder, inputVertexAttr->getDataType()),
        builder.getIntValue(builder.getIntType(), 3));
    arrayInst = builder.createGlobalParam(builder.getPtrType(
        arrayType,
        AccessQualifier::Immutable,
        AddressSpace::Input,
        builder.getDefaultBufferLayoutType()));
    context->mapVertexInputToPerVertexArray[inputVertexAttr] = arrayInst;
    builder.addDecoration(arrayInst, kIROp_PerVertexDecoration);

    // Clone decorations from original input.
    for (auto decoration : inputVertexAttr->getDecorations())
    {
        switch (decoration->getOp())
        {
        case kIROp_InterpolationModeDecoration:
            continue;
        default:
            cloneDecoration(decoration, arrayInst);
            break;
        }
    }
    return arrayInst;
}

void tryReplaceUsesOfStageInput(
    GLSLLegalizationContext* context,
    ScalarizedVal val,
    IRInst* originalVal)
{
    switch (val.flavor)
    {
    case ScalarizedVal::Flavor::value:
        {
            traverseUses(
                originalVal,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    IRBuilder builder(user);
                    setInsertBeforeOrdinaryInst(&builder, user);
                    builder.replaceOperand(use, val.irValue);
                });
        }
        break;
    case ScalarizedVal::Flavor::address:
        {
            bool needMaterialize = false;
            if (as<IRPtrTypeBase>(val.irValue->getDataType()))
            {
                if (!as<IRPtrTypeBase>(originalVal->getDataType()))
                {
                    needMaterialize = true;
                }
            }
            traverseUses(
                originalVal,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    if (user->getOp() == kIROp_GetPerVertexInputArray)
                    {
                        auto arrayInst = getOrCreatePerVertexInputArray(context, val.irValue);
                        user->replaceUsesWith(arrayInst);
                        user->removeAndDeallocate();
                        return;
                    }
                    IRBuilder builder(user);
                    setInsertBeforeOrdinaryInst(&builder, user);
                    if (needMaterialize)
                    {
                        auto materializedVal = materializeValue(&builder, val);
                        builder.replaceOperand(use, materializedVal);
                    }
                    else
                    {
                        builder.replaceOperand(use, val.irValue);
                    }
                });
        }
        break;
    case ScalarizedVal::Flavor::typeAdapter:
        {
            traverseUses(
                originalVal,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    IRBuilder builder(user);
                    setInsertBeforeOrdinaryInst(&builder, user);
                    auto typeAdapter = as<ScalarizedTypeAdapterValImpl>(val.impl);
                    switch (user->getOp())
                    {
                    case kIROp_Load:
                        {
                            auto materialized = materializeValue(&builder, val);
                            user->replaceUsesWith(materialized);
                            user->removeAndDeallocate();
                        }
                        break;
                    case kIROp_GetElementPtr:
                        {
                            auto actualElementType =
                                getElementType(builder, typeAdapter->actualType);
                            auto pretendElementType =
                                getElementType(builder, typeAdapter->pretendType);
                            SLANG_ASSERT(actualElementType && pretendElementType);
                            auto subscriptVal = getSubscriptVal(
                                &builder,
                                (IRType*)actualElementType,
                                typeAdapter->val,
                                user->getOperand(1));
                            if (actualElementType != pretendElementType)
                            {
                                subscriptVal = adaptType(
                                    &builder,
                                    subscriptVal,
                                    pretendElementType,
                                    actualElementType);
                            }
                            tryReplaceUsesOfStageInput(context, subscriptVal, user);
                        }
                        break;
                    case kIROp_FieldAddress:
                        {
                            auto key = (IRStructKey*)user->getOperand(1);
                            auto pretendFieldType = getFieldType(typeAdapter->pretendType, key);
                            auto actualFieldType = getFieldType(typeAdapter->actualType, key);
                            SLANG_ASSERT(pretendFieldType && actualFieldType);
                            auto newFieldVal =
                                extractField(&builder, typeAdapter->val, kMaxUInt, key);
                            if (pretendFieldType != actualFieldType)
                            {
                                newFieldVal = adaptType(
                                    &builder,
                                    newFieldVal,
                                    pretendFieldType,
                                    actualFieldType);
                            }
                            tryReplaceUsesOfStageInput(context, newFieldVal, user);
                        }
                        break;
                    default:
                        {
                            auto materialized = materializeValue(&builder, val);
                            auto tmpVar = builder.emitVar(materialized->getDataType());
                            builder.emitStore(tmpVar, materialized);
                            use->set(tmpVar);
                        }
                        break;
                    }
                });
        }
        break;
    case ScalarizedVal::Flavor::arrayIndex:
        {
            traverseUses(
                originalVal,
                [&](IRUse* use)
                {
                    auto arrayIndexImpl = as<ScalarizedArrayIndexValImpl>(val.impl);
                    auto user = use->getUser();
                    IRBuilder builder(user);
                    setInsertBeforeOrdinaryInst(&builder, user);
                    auto subscriptVal = getSubscriptVal(
                        &builder,
                        arrayIndexImpl->elementType,
                        arrayIndexImpl->arrayVal,
                        arrayIndexImpl->index);
                    setInsertBeforeOrdinaryInst(&builder, user);
                    auto materializedInner = materializeValue(&builder, subscriptVal);
                    if (user->getOp() == kIROp_Load)
                    {
                        user->replaceUsesWith(materializedInner);
                        user->removeAndDeallocate();
                    }
                    else
                    {
                        auto tmpVar = builder.emitVar(materializedInner->getDataType());
                        builder.emitStore(tmpVar, materializedInner);
                        use->set(tmpVar);
                    }
                });
            break;
        }
    case ScalarizedVal::Flavor::tuple:
        {
            auto tupleVal = as<ScalarizedTupleValImpl>(val.impl);
            traverseUses(
                originalVal,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    IRBuilder builder(user);
                    setInsertBeforeOrdinaryInst(&builder, user);

                    switch (user->getOp())
                    {
                    case kIROp_FieldExtract:
                    case kIROp_FieldAddress:
                        {
                            auto fieldKey = user->getOperand(1);
                            ScalarizedVal fieldVal;
                            for (auto element : tupleVal->elements)
                            {
                                if (element.key == fieldKey)
                                {
                                    fieldVal = element.val;
                                    break;
                                }
                                if (auto tupleValType =
                                        as<ScalarizedTupleValImpl>(element.val.impl))
                                {
                                    for (auto tupleElement : tupleValType->elements)
                                    {
                                        if (tupleElement.key == fieldKey)
                                        {
                                            fieldVal = tupleElement.val;
                                            break;
                                        }
                                    }
                                }
                                if (fieldVal.flavor != ScalarizedVal::Flavor::none)
                                {
                                    break;
                                }
                            }
                            if (fieldVal.flavor != ScalarizedVal::Flavor::none)
                            {
                                tryReplaceUsesOfStageInput(context, fieldVal, user);
                            }
                        }
                        break;
                    case kIROp_GetElementPtr:
                        {
                            ScalarizedVal subscriptVal;
                            if (tupleVal->isElementArray)
                            {
                                // The `GetElementPtr` subscripts the array
                                // the tuple replaced. When the tuple still
                                // carries an unconsumed enclosing dimension
                                // (created under a per-vertex/per-control-point
                                // declarator), the declared value's outermost
                                // dimension is that enclosing one and the index
                                // passes through to every leaf; otherwise the
                                // tuple directly represents the indexed array
                                // and the index selects a user element.
                                if (tupleVal->enclosingDimPending)
                                {
                                    subscriptVal = getSubscriptValThroughOuterArray(
                                        &builder,
                                        val,
                                        user->getOperand(1));
                                }
                                else
                                {
                                    subscriptVal = selectElementOfElementArray(
                                        &builder,
                                        val,
                                        user->getOperand(1));
                                }
                            }
                            else
                            {
                                auto arrayType = as<IRArrayTypeBase>(tupleVal->type);
                                SLANG_ASSERT(arrayType);
                                subscriptVal = getSubscriptVal(
                                    &builder,
                                    (IRType*)arrayType->getElementType(),
                                    val,
                                    user->getOperand(1));
                            }
                            tryReplaceUsesOfStageInput(context, subscriptVal, user);
                        }
                        break;
                    case kIROp_Load:
                        {
                            auto materializedVal = materializeTupleValue(&builder, val);
                            user->replaceUsesWith(materializedVal);
                            user->removeAndDeallocate();
                        }
                        break;
                    }
                });
        }
        break;
    }
}

void legalizeEntryPointParameterForGLSL(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRFunc* func,
    IRParam* pp,
    IRVarLayout* paramLayout)
{
    auto builder = context->getBuilder();
    auto stage = context->getStage();

    // (JS): In the legalization process parameters are moved from the entry point.
    // So when we get to emit we have a problem in that we can't use parameters to find important
    // decorations And in the future we will not have front end 'Layout' available. To work around
    // this, we take the decorations that need special handling from parameters and put them on the
    // IRFunc.
    //
    // This is only appropriate of course if there is only one of each for all parameters...
    // which is what current emit code assumes, but may not be more generally applicable.
    if (auto geomDecor = pp->findDecoration<IRGeometryInputPrimitiveTypeDecoration>())
    {
        // The topology is normally on the function already (recorded at lowering); a parameter
        // that still carries it must agree. Linked or deserialized IR may carry it only on the
        // parameter, so lift it in that case. Mirrors the IRStreamOutputTypeDecoration handling
        // below.
        if (auto existing = func->findDecoration<IRGeometryInputPrimitiveTypeDecoration>())
        {
            SLANG_ASSERT(existing->getOp() == geomDecor->getOp());
        }
        else
        {
            builder->addDecoration(func, geomDecor->getOp());
        }
    }

    // There *can* be multiple streamout parameters, to an entry point (points if nothing else)
    {
        IRType* type = pp->getFullType();
        // Strip out type
        if (auto outType = as<IROutParamTypeBase>(type))
        {
            type = outType->getValueType();
        }

        if (auto streamType = as<IRHLSLStreamOutputType>(type))
        {
            if ([[maybe_unused]] auto decor = func->findDecoration<IRStreamOutputTypeDecoration>())
            {
                // If it has the same stream out type, we *may* be ok (might not work for all types
                // of streams)
                SLANG_ASSERT(decor->getStreamType()->getOp() == streamType->getOp());
            }
            else
            {
                builder->addDecoration(func, kIROp_StreamOutputTypeDecoration, streamType);
            }
        }
    }

    // Lift Mesh Output decorations to the function
    // TODO: Ellie, check for duplication and assert consistency
    if (stage == Stage::Mesh)
    {
        if (auto d = pp->findDecoration<IRMeshOutputDecoration>())
        {
            // It's illegal to have differently sized indices and primitives
            // outputs, for consistency, only attach a PrimitivesDecoration to
            // the function.
            auto op = as<IRIndicesDecoration>(d) ? kIROp_PrimitivesDecoration : d->getOp();
            builder->addDecoration(func, op, d->getMaxSize());
        }
    }

    // We need to create a global variable that will replace the parameter.
    // It seems superficially obvious that the variable should have
    // the same type as the parameter.
    // However, if the parameter was a pointer, in order to
    // support `out` or `in out` parameter passing, we need
    // to be sure to allocate a variable of the pointed-to
    // type instead.
    //
    // We also need to replace uses of the parameter with
    // uses of the variable, and the exact logic there
    // will differ a bit between the pointer and non-pointer
    // cases.
    auto paramType = pp->getDataType();
    auto valueType = paramType;
    // First we will special-case stage input/outputs that
    // don't fit into the standard varying model.
    // - Geometry shader output streams
    // - Mesh shader outputs
    // - Mesh shader payload input
    if (auto paramPtrType = as<IRPtrTypeBase>(paramType))
    {
        valueType = paramPtrType->getValueType();
    }
    if (const auto gsStreamType = as<IRHLSLStreamOutputType>(valueType); gsStreamType)
    {
        // An output stream type like `TriangleStream<Foo>` should
        // more or less translate into `out Foo` (plus scalarization).

        auto globalOutputVal = createGLSLGlobalVaryings(
            context,
            codeGenContext,
            builder,
            valueType,
            paramLayout,
            LayoutResourceKind::VaryingOutput,
            stage,
            pp);

        // A GS output stream might be passed into other
        // functions, so that we should really be modifying
        // any function that has one of these in its parameter
        // list.
        //
        HashSet<IRInst*> workListSet;
        List<IRFunc*> workList;
        workList.add(func);
        workListSet.add(func);
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto f = workList[i];
            for (auto bb = f->getFirstBlock(); bb; bb = bb->getNextBlock())
            {
                for (auto ii = bb->getFirstInst(); ii; ii = ii->getNextInst())
                {
                    // Is it a call?
                    if (ii->getOp() != kIROp_Call)
                        continue;

                    // Is it calling the append operation?
                    auto callee = getResolvedInstForDecorations(ii->getOperand(0));
                    if (callee->getOp() != kIROp_Func)
                        continue;

                    if (getBuiltinFuncEnum(callee) != KnownBuiltinDeclName::GeometryStreamAppend)
                    {
                        // If we are calling a function that takes a output stream as a parameter,
                        // we need to add it to the work list to be processed.
                        for (UInt a = 1; a < ii->getOperandCount(); a++)
                        {
                            auto argType = ii->getOperand(a)->getDataType();
                            if (auto ptrTypeBase = as<IRPtrTypeBase>(argType))
                                argType = ptrTypeBase->getValueType();
                            if (as<IRHLSLStreamOutputType>(argType))
                            {
                                if (workListSet.add(callee))
                                    workList.add(as<IRFunc>(callee));
                                break;
                            }
                        }
                        continue;
                    }

                    // Okay, we have a declaration, and we want to modify it!

                    setInsertBeforeOrdinaryInst(builder, ii);

                    assign(builder, globalOutputVal, ScalarizedVal::value(ii->getOperand(2)));
                }
            }
        }

        // We will still have references to the parameter coming
        // from the `EmitVertex` calls, so we need to replace it
        // with something. There isn't anything reasonable to
        // replace it with that would have the right type, so
        // we will replace it with an undefined value, knowing
        // that the emitted code will not actually reference it.
        //
        // TODO: This approach to generating geometry shader code
        // is not ideal, and we should strive to find a better
        // approach that involes coding the `EmitVertex` operation
        // directly in the core module, similar to how ray-tracing
        // operations like `TraceRay` are handled.
        //
        builder->setInsertBefore(func->getFirstBlock()->getFirstOrdinaryInst());
        auto undefinedVal = builder->getPoison(pp->getFullType());
        pp->replaceUsesWith(undefinedVal);

        return;
    }
    if (auto meshOutputType = as<IRMeshOutputType>(valueType))
    {
        return legalizeMeshOutputParam(
            context,
            codeGenContext,
            func,
            pp,
            paramLayout,
            meshOutputType);
    }
    if (auto patchType = as<IRHLSLPatchType>(valueType))
    {
        return legalizePatchParam(context, codeGenContext, func, pp, paramLayout, patchType);
    }
    if (pp->findDecoration<IRHLSLMeshPayloadDecoration>())
    {
        return legalizeMeshPayloadInputParam(context, codeGenContext, pp);
    }

    // When we have an HLSL ray tracing shader entry point,
    // we don't want to translate the inputs/outputs for GLSL/SPIR-V
    // according to our default rules, for two reasons:
    //
    // 1. The input and output for these stages are expected to
    // be packaged into `struct` types rather than be scalarized,
    // so the usual scalarization approach we take here should
    // not be applied.
    //
    // 2. An `in out` parameter isn't just sugar for a combination
    // of an `in` and an `out` parameter, and instead represents the
    // read/write "payload" that was passed in. It should legalize
    // to a single variable, and we can lower reads/writes of it
    // directly, rather than introduce an intermediate temporary.
    //
    switch (stage)
    {
    default:
        break;

    case Stage::AnyHit:
    case Stage::Callable:
    case Stage::ClosestHit:
    case Stage::Intersection:
    case Stage::Miss:
    case Stage::RayGeneration:
        return;
    }

    // Is the parameter type a special pointer type
    // that indicates the parameter is used for `out`
    // or `inout` access?
    if (as<IROutParamTypeBase>(paramType))
    {
        // Okay, we have the more interesting case here,
        // where the parameter was being passed by reference.
        // We are going to create a local variable of the appropriate
        // type, which will replace the parameter, along with
        // one or more global variables for the actual input/output.
        setInsertAfterOrdinaryInst(builder, pp);
        auto localVariable = builder->emitVar(valueType);
        auto localVal = ScalarizedVal::address(localVariable);

        if (const auto inOutType = as<IRBorrowInOutParamType>(paramType); inOutType)
        {
            // In the `in out` case we need to declare two
            // sets of global variables: one for the `in`
            // side and one for the `out` side.
            auto globalInputVal = createGLSLGlobalVaryings(
                context,
                codeGenContext,
                builder,
                valueType,
                paramLayout,
                LayoutResourceKind::VaryingInput,
                stage,
                pp);

            assign(builder, localVal, globalInputVal);
        }

        // Any places where the original parameter was used inside
        // the function body should instead use the new local variable.
        // Since the parameter was a pointer, we use the variable instruction
        // itself (which is an `alloca`d pointer) directly:
        pp->replaceUsesWith(localVariable);

        // We also need one or more global variables to write the output to
        // when the function is done. We create them here.
        auto globalOutputVal = createGLSLGlobalVaryings(
            context,
            codeGenContext,
            builder,
            valueType,
            paramLayout,
            LayoutResourceKind::VaryingOutput,
            stage,
            pp);

        // Now we need to iterate over all the blocks in the function looking
        // for any `return*` instructions, so that we can write to the output variable
        for (auto bb = func->getFirstBlock(); bb; bb = bb->getNextBlock())
        {
            auto terminatorInst = bb->getLastInst();
            if (!terminatorInst)
                continue;

            switch (terminatorInst->getOp())
            {
            default:
                continue;

            case kIROp_Return:
                break;
            }

            // We dont' re-use `builder` here because we don't want to
            // disrupt the source location it is using for inserting
            // temporary variables at the top of the function.
            //
            IRBuilder terminatorBuilder(func);
            terminatorBuilder.setInsertBefore(terminatorInst);

            // Assign from the local variabel to the global output
            // variable before the actual `return` takes place.
            assign(&terminatorBuilder, globalOutputVal, localVal);
        }
    }
    else if (auto ptrType = as<IRPtrTypeBase>(paramType))
    {
        // This is the case where the parameter is passed by const
        // reference. We simply replace existing uses of the parameter
        // with the real global variable.
        SLANG_ASSERT(
            ptrType->getOp() == kIROp_BorrowInParamType ||
            ptrType->getAddressSpace() == AddressSpace::Input ||
            ptrType->getAddressSpace() == AddressSpace::BuiltinInput);

        auto globalValue = createGLSLGlobalVaryings(
            context,
            codeGenContext,
            builder,
            valueType,
            paramLayout,
            LayoutResourceKind::VaryingInput,
            stage,
            pp);
        tryReplaceUsesOfStageInput(context, globalValue, pp);

        // Domain shader patch constant inputs: a varying input that isn't
        // InputPatch/OutputPatch (handled by legalizePatchParam above).
        // Patch constants are always passed by const reference
        // (translateEntryPointInParamToBorrow).
        if (stage == Stage::Domain)
        {
            SLANG_ASSERT(!as<IRHLSLPatchType>(valueType));
            addPatchDecorationToNonSystemValueLeaves(builder, globalValue);
        }

        for (auto dec : pp->getDecorations())
        {
            if (dec->getOp() != kIROp_GlobalVariableShadowingGlobalParameterDecoration)
                continue;
            auto globalVar = dec->getOperand(0);
            // Route by the scalarized shape, not by the proxy var's syntactic type.
            // A struct scalarizes to a `tuple` whether standalone or array-nested
            // (`in triangle S arr[3];`); the array-nested proxy var has array type even
            // though its scalarized value is a tuple, so a syntactic type test does not
            // identify the tuple case. `tryReplaceUsesOfStageInput` rewrites the reads of
            // a tuple structurally (by array element, then by field); it leaves the proxy
            // var and the stores that initialize it in place (they persist to the emitted
            // output). The `address` branch below instead splices in the real input and
            // deallocates the proxy here.
            if (globalValue.flavor == ScalarizedVal::Flavor::tuple)
            {
                tryReplaceUsesOfStageInput(context, globalValue, globalVar);
            }
            else
            {
                IRInst* realGlobalVar = nullptr;
                if (globalValue.flavor == ScalarizedVal::Flavor::address)
                {
                    realGlobalVar = globalValue.irValue;
                }
                else
                    // Other flavors (e.g. a top-level `typeAdapter` for a
                    // type-adapted system value) had their uses rewritten by the
                    // `tryReplaceUsesOfStageInput(context, globalValue, pp)` call above,
                    // so there is nothing to splice here.
                    continue;
                SLANG_ASSERT(realGlobalVar);

                // Remove all stores into the global var introduced during
                // the initial glsl global var translation pass since we are
                // going to replace the global var with a pointer to the real
                // input, and it makes no sense to store values into such real
                // input locations.
                traverseUses(
                    globalVar,
                    [&](IRUse* use)
                    {
                        auto user = use->getUser();
                        if (auto store = as<IRStore>(user))
                        {
                            if (store->getPtrUse() == use)
                            {
                                store->removeAndDeallocate();
                            }
                        }
                    });
                globalVar->replaceUsesWith(realGlobalVar);
                globalVar->removeAndDeallocate();
            }
        }
    }
    else
    {
        // This is the "easy" case where the parameter wasn't
        // being passed by reference. We start by just creating
        // one or more global variables to represent the parameter,
        // and attach the required layout information to it along
        // the way.

        auto globalValue = createGLSLGlobalVaryings(
            context,
            codeGenContext,
            builder,
            paramType,
            paramLayout,
            LayoutResourceKind::VaryingInput,
            stage,
            pp);
        tryReplaceUsesOfStageInput(context, globalValue, pp);

        // we have a simple struct which represents all materialized GlobalParams, this
        // struct will replace the no longer needed global variable which proxied as a
        // GlobalParam.
        IRInst* materialized = materializeValue(builder, globalValue);

        // We next need to replace all uses of the proxy variable with the actual GlobalParam
        pp->replaceUsesWith(materialized);

        // GlobalParams use use a OpStore to copy its data into a global
        // variable intermediary. We will follow the uses of this intermediary
        // and replace all some of the uses (function calls and SPIRV Operands)
        Dictionary<IRBlock*, IRInst*> blockToMaterialized;
        IRBuilder replaceBuilder(materialized);
        for (auto dec : pp->getDecorations())
        {
            if (dec->getOp() != kIROp_GlobalVariableShadowingGlobalParameterDecoration)
                continue;
            auto globalVar = dec->getOperand(0);
            auto globalVarType = cast<IRPtrTypeBase>(globalVar->getDataType())->getValueType();
            auto key = dec->getOperand(1);

            // we will be replacing uses of `globalVarToReplace`. We need globalVarToReplaceNextUse
            // to catch the next use before it is removed from the list of uses.
            IRUse* globalVarToReplaceNextUse;
            for (auto globalVarUse = globalVar->firstUse; globalVarUse;
                 globalVarUse = globalVarToReplaceNextUse)
            {
                globalVarToReplaceNextUse = globalVarUse->nextUse;
                auto user = globalVarUse->getUser();
                switch (user->getOp())
                {
                case kIROp_SPIRVAsmOperandInst:
                case kIROp_Call:
                    {
                        for (Slang::UInt operandIndex = 0; operandIndex < user->getOperandCount();
                             operandIndex++)
                        {
                            auto operand = user->getOperand(operandIndex);
                            auto operandUse = user->getOperands() + operandIndex;
                            if (operand != globalVar)
                                continue;

                            // a GlobalParam may be used across functions/blocks, we need to
                            // materialize at a minimum 1 struct per block.
                            auto callingBlock = getBlock(user);
                            bool found =
                                blockToMaterialized.tryGetValue(callingBlock, materialized);
                            if (!found)
                            {
                                replaceBuilder.setInsertBefore(
                                    callingBlock->getFirstOrdinaryInst());
                                materialized = materializeValue(&replaceBuilder, globalValue);
                                blockToMaterialized.set(callingBlock, materialized);
                            }

                            setInsertBeforeOrdinaryInst(builder, user);
                            auto field =
                                replaceBuilder.emitFieldExtract(globalVarType, materialized, key);
                            replaceBuilder.replaceOperand(operandUse, field);
                            break;
                        }
                        break;
                    }
                default:
                    break;
                }
                continue;
            }
        }
    }
}

bool shouldUseOriginalEntryPointName(CodeGenContext* codeGenContext)
{
    if (auto hlslOptions = codeGenContext->getTargetProgram()->getHLSLToVulkanLayoutOptions())
    {
        if (hlslOptions->getUseOriginalEntryPointName())
        {
            return true;
        }
    }
    return false;
}

void getAllNullLocationRayObjectsAndUsedLocations(
    IRModule* module,
    List<IRInst*>* nullRayObjects,
    HashSet<IRIntegerValue>* rayPayload,
    HashSet<IRIntegerValue>* callablePayload,
    HashSet<IRIntegerValue>* hitObjectAttribute)
{
    for (auto inst : module->getGlobalInsts())
    {
        auto instOp = inst->getOp();
        IRIntegerValue intLitVal = 0;
        if (instOp != kIROp_GlobalParam && instOp != kIROp_GlobalVar)
            continue;
        for (auto decor : inst->getDecorations())
        {
            switch (decor->getOp())
            {
            case kIROp_VulkanRayPayloadDecoration:
            case kIROp_VulkanRayPayloadInDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal == -1)
                {
                    nullRayObjects->add(inst);
                    goto getAllNullLocationRayObjectsAndUsedLocations_end;
                }
                rayPayload->add(intLitVal);
                goto getAllNullLocationRayObjectsAndUsedLocations_end;
            case kIROp_VulkanCallablePayloadDecoration:
            case kIROp_VulkanCallablePayloadInDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal == -1)
                {
                    nullRayObjects->add(inst);
                    goto getAllNullLocationRayObjectsAndUsedLocations_end;
                }
                callablePayload->add(intLitVal);
                goto getAllNullLocationRayObjectsAndUsedLocations_end;
            case kIROp_VulkanHitObjectAttributesDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal == -1)
                {
                    nullRayObjects->add(inst);
                    goto getAllNullLocationRayObjectsAndUsedLocations_end;
                }
                hitObjectAttribute->add(intLitVal);
                goto getAllNullLocationRayObjectsAndUsedLocations_end;
            }
        }
    getAllNullLocationRayObjectsAndUsedLocations_end:;
    }
}
void assignRayPayloadHitObjectAttributeLocations(IRModule* module)
{
    List<IRInst*> nullRayObjects;
    HashSet<IRIntegerValue> rayPayloadLocations;
    HashSet<IRIntegerValue> callablePayloadLocations;
    HashSet<IRIntegerValue> hitObjectAttributeLocations;
    getAllNullLocationRayObjectsAndUsedLocations(
        module,
        &nullRayObjects,
        &rayPayloadLocations,
        &callablePayloadLocations,
        &hitObjectAttributeLocations);

    IRIntegerValue rayPayloadCounter = 0;
    IRIntegerValue callablePayloadCounter = 0;
    IRIntegerValue hitObjectAttributeCounter = 0;

    IRBuilder builder(module);
    for (auto inst : nullRayObjects)
    {
        IRInst* location = nullptr;
        IRIntegerValue intLitVal = 0;
        for (auto decor : inst->getDecorations())
        {
            switch (decor->getOp())
            {
            case kIROp_VulkanRayPayloadDecoration:
            case kIROp_VulkanRayPayloadInDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal >= 0)
                    goto assignRayPayloadHitObjectAttributeLocations_end;
                while (rayPayloadLocations.contains(rayPayloadCounter))
                {
                    rayPayloadCounter++;
                }
                setInsertBeforeOrdinaryInst(&builder, inst);
                location = builder.getIntValue(builder.getIntType(), rayPayloadCounter);
                decor->setOperand(0, location);
                rayPayloadCounter++;
                goto assignRayPayloadHitObjectAttributeLocations_end;
            case kIROp_VulkanCallablePayloadDecoration:
            case kIROp_VulkanCallablePayloadInDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal >= 0)
                    goto assignRayPayloadHitObjectAttributeLocations_end;
                while (callablePayloadLocations.contains(callablePayloadCounter))
                {
                    callablePayloadCounter++;
                }
                setInsertBeforeOrdinaryInst(&builder, inst);
                location = builder.getIntValue(builder.getIntType(), callablePayloadCounter);
                decor->setOperand(0, location);
                callablePayloadCounter++;
                goto assignRayPayloadHitObjectAttributeLocations_end;
            case kIROp_VulkanHitObjectAttributesDecoration:
                intLitVal = as<IRIntLit>(decor->getOperand(0))->getValue();
                if (intLitVal >= 0)
                    goto assignRayPayloadHitObjectAttributeLocations_end;
                while (hitObjectAttributeLocations.contains(hitObjectAttributeCounter))
                {
                    hitObjectAttributeCounter++;
                }
                setInsertBeforeOrdinaryInst(&builder, inst);
                location = builder.getIntValue(builder.getIntType(), hitObjectAttributeCounter);
                decor->setOperand(0, location);
                hitObjectAttributeCounter++;
                goto assignRayPayloadHitObjectAttributeLocations_end;
            default:
                break;
            }
        }
    assignRayPayloadHitObjectAttributeLocations_end:;
    }
}

void rewriteReturnToOutputStore(IRBuilder& builder, IRFunc* func, ScalarizedVal resultGlobal)
{
    for (auto bb = func->getFirstBlock(); bb; bb = bb->getNextBlock())
    {
        auto returnInst = as<IRReturn>(bb->getTerminator());
        if (!returnInst)
            continue;

        IRInst* returnValue = returnInst->getVal();

        // Make sure we add these instructions to the right block
        builder.setInsertInto(bb);

        // Write to our global variable(s) from the value being returned.
        assign(&builder, resultGlobal, ScalarizedVal::value(returnValue));

        // Emit a `return void_val` to end the block
        builder.emitReturn();

        // Remove the old `returnVal` instruction.
        returnInst->removeAndDeallocate();
    }
}

ScalarizedVal legalizeEntryPointReturnValueForGLSL(
    GLSLLegalizationContext* context,
    CodeGenContext* codeGenContext,
    IRBuilder& builder,
    IRFunc* func,
    IRVarLayout* resultLayout)
{
    ScalarizedVal result;
    auto resultType = func->getResultType();
    if (as<IRVoidType>(resultType))
    {
        // In this case, the function doesn't return a value
        // so we don't need to transform its `return` sites.
        //
        // We can also use this opportunity to quickly
        // check if the function has any parameters, and if
        // it doesn't use the chance to bail out immediately.
        if (func->getParamCount() == 0)
        {
            // This function is already legal for GLSL
            // (at least in terms of parameter/result signature),
            // so we won't bother doing anything at all.
            return result;
        }

        // If the function does have parameters, then we need
        // to let the logic later in this function handle them.
    }
    else
    {
        // Function returns a value, so we need
        // to introduce a new global variable
        // to hold that value, and then replace
        // any `returnVal` instructions with
        // code to write to that variable.

        ScalarizedVal resultGlobal = createGLSLGlobalVaryings(
            context,
            codeGenContext,
            &builder,
            resultType,
            resultLayout,
            LayoutResourceKind::VaryingOutput,
            context->stage,
            func);
        result = resultGlobal;

        if (auto entryPointDecor = func->findDecoration<IREntryPointDecoration>())
        {
            if (entryPointDecor->getProfile().getStage() == Stage::Hull)
            {
                builder.setInsertBefore(func->getFirstBlock()->getFirstOrdinaryInst());
                auto index = getOrCreateBuiltinParamForHullShader(
                    context,
                    toSlice("SV_OutputControlPointID"));
                resultGlobal = getSubscriptVal(&builder, resultType, resultGlobal, index);
            }
        }
        rewriteReturnToOutputStore(builder, func, resultGlobal);
    }
    return result;
}


void legalizeTargetBuiltinVar(GLSLLegalizationContext& context)
{
    List<KeyValuePair<IRTargetBuiltinVarName, IRInst*>> workItems;
    for (auto [builtinVarName, varInst] : context.builtinVarMap)
    {
        if (targetBuiltinRequiresLegalization(builtinVarName))
        {
            workItems.add(KeyValuePair(builtinVarName, varInst));
        }
    }

    auto getOrCreateBuiltinVar = [&](IRTargetBuiltinVarName name, IRType* type)
    {
        if (auto var = context.builtinVarMap.tryGetValue(name))
            return *var;
        IRBuilder builder(context.entryPointFunc);
        builder.setInsertBefore(context.entryPointFunc);
        IRInst* var = builder.createGlobalParam(type);
        builder.addTargetBuiltinVarDecoration(var, name);
        return var;
    };
    for (auto& kv : workItems)
    {
        auto builtinVarName = kv.key;
        auto varInst = kv.value;

        // Repalce SV_InstanceID with gl_InstanceIndex - gl_BaseInstance.
        if (builtinVarName == IRTargetBuiltinVarName::HlslInstanceID)
        {
            auto instanceIndex = getOrCreateBuiltinVar(
                IRTargetBuiltinVarName::SpvInstanceIndex,
                varInst->getDataType());
            auto baseInstance = getOrCreateBuiltinVar(
                IRTargetBuiltinVarName::SpvBaseInstance,
                varInst->getDataType());
            traverseUses(
                varInst,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    if (user->getOp() == kIROp_Load)
                    {
                        IRBuilder builder(use->getUser());
                        builder.setInsertBefore(use->getUser());
                        auto sub = builder.emitSub(
                            tryGetPointedToType(&builder, varInst->getDataType()),
                            builder.emitLoad(instanceIndex),
                            builder.emitLoad(baseInstance));
                        user->replaceUsesWith(sub);
                    }
                });

            // For unused parameters (like with -preserve-params), also update the builtin
            // decoration to ensure SPIR-V emitter sees the correct builtin
            IRBuilder builder(varInst);
            builder.addTargetBuiltinVarDecoration(
                varInst,
                IRTargetBuiltinVarName::SpvInstanceIndex);
        }
        // Repalce SV_VertexID with gl_VertexIndex - gl_BaseVertex.
        else if (builtinVarName == IRTargetBuiltinVarName::HlslVertexID)
        {
            auto vertexIndex = getOrCreateBuiltinVar(
                IRTargetBuiltinVarName::SpvVertexIndex,
                varInst->getDataType());
            auto baseVertex = getOrCreateBuiltinVar(
                IRTargetBuiltinVarName::SpvBaseVertex,
                varInst->getDataType());
            traverseUses(
                varInst,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    if (user->getOp() == kIROp_Load)
                    {
                        IRBuilder builder(use->getUser());
                        builder.setInsertBefore(use->getUser());
                        auto sub = builder.emitSub(
                            tryGetPointedToType(&builder, varInst->getDataType()),
                            builder.emitLoad(vertexIndex),
                            builder.emitLoad(baseVertex));
                        user->replaceUsesWith(sub);
                    }
                });

            // For unused parameters (like with -preserve-params), also update the builtin
            // decoration to ensure SPIR-V emitter sees the correct builtin
            IRBuilder builder(varInst);
            builder.addTargetBuiltinVarDecoration(varInst, IRTargetBuiltinVarName::SpvVertexIndex);
        }
    }
}

void legalizeEntryPointForGLSL(
    Session* session,
    IRModule* module,
    IRFunc* func,
    CodeGenContext* codeGenContext,
    ShaderExtensionTracker* glslExtensionTracker)
{
    auto entryPointDecor = func->findDecoration<IREntryPointDecoration>();
    SLANG_ASSERT(entryPointDecor);

    auto stage = entryPointDecor->getProfile().getStage();

    auto layoutDecoration = func->findDecoration<IRLayoutDecoration>();
    SLANG_ASSERT(layoutDecoration);

    auto entryPointLayout = as<IREntryPointLayout>(layoutDecoration->getLayout());
    SLANG_ASSERT(entryPointLayout);


    GLSLLegalizationContext context;
    context.session = session;
    context.stage = stage;
    context.entryPointFunc = func;
    context.sink = codeGenContext->getSink();
    context.glslExtensionTracker = glslExtensionTracker;

    // We require that the entry-point function has no calls,
    // because otherwise we'd invalidate the signature
    // at all existing call sites.
    //
    // TODO: the right thing to do here is to split any
    // function that both gets called as an entry point
    // and as an ordinary function.
    for (auto use = func->firstUse; use; use = use->nextUse)
        SLANG_ASSERT(use->getUser()->getOp() != kIROp_Call);

    // Require SPIRV version based on the stage.
    switch (stage)
    {
    case Stage::Mesh:
    case Stage::Amplification:
        glslExtensionTracker->requireSPIRVVersion(SemanticVersion(1, 4, 0));
        break;
    case Stage::AnyHit:
    case Stage::Callable:
    case Stage::Miss:
    case Stage::RayGeneration:
    case Stage::Intersection:
    case Stage::ClosestHit:
        glslExtensionTracker->requireSPIRVVersion(SemanticVersion(1, 4, 0));
        break;
    }

    // For hull shaders, we need to convert it to single return form, because
    // we need to insert a barrier after the main body, then invoke the
    // patch constant function after the barrier.
    if (stage == Stage::Hull)
    {
        convertFuncToSingleReturnForm(module, func);
    }

    // We create a dummy IR builder, since some of
    // the functions require it.
    //
    // TODO: make some of these free functions...
    //
    IRBuilder builder(module);
    builder.setInsertInto(func);

    context.builder = &builder;

    // Rename the entrypoint to "main" to conform to GLSL standard,
    // if the compile options require us to do it.
    if (!shouldUseOriginalEntryPointName(codeGenContext) &&
        codeGenContext->getEntryPointCount() == 1)
    {
        entryPointDecor->setName(builder.getStringValue(UnownedStringSlice("main")));
    }

    // We will start by looking at the return type of the
    // function, because that will enable us to do an
    // early-out check to avoid more work.
    //
    // Specifically, we need to check if the function has
    // a `void` return type, because there is no work
    // to be done on its return value in that case.
    auto scalarizedGlobalOutput = legalizeEntryPointReturnValueForGLSL(
        &context,
        codeGenContext,
        builder,
        func,
        entryPointLayout->getResultLayout());

    // For hull shaders, insert the invocation of the patch constant function
    // at the end of the entrypoint now.
    if (stage == Stage::Hull)
    {
        invokePatchConstantFuncInHullShader(&context, codeGenContext, scalarizedGlobalOutput);
    }

    // The parameters of the entry point become global inputs and outputs below, so none of
    // their debug variables remains an argument.
    auto originalParams = collectParams(func);

    // Special handling for ray tracing shaders
    switch (stage)
    {
    case Stage::AnyHit:
    case Stage::Callable:
    case Stage::ClosestHit:
    case Stage::Intersection:
    case Stage::Miss:
    case Stage::RayGeneration:
        consolidateRayTracingParameters(&context, func);
        break;
    default:
        break;
    }

    // Next we will walk through any parameters of the entry-point function,
    // and turn them into global variables.
    if (auto firstBlock = func->getFirstBlock())
    {
        for (auto pp = firstBlock->getFirstParam(); pp; pp = pp->getNextParam())
        {
            // Any initialization code we insert for parameters needs
            // to be at the start of the "ordinary" instructions in the block:
            builder.setInsertBefore(firstBlock->getFirstOrdinaryInst());

            // We assume that the entry-point parameters will all have
            // layout information attached to them, which is kept up-to-date
            // by any transformations affecting the parameter list.
            //
            auto paramLayoutDecoration = pp->findDecoration<IRLayoutDecoration>();
            SLANG_ASSERT(paramLayoutDecoration);
            auto paramLayout = as<IRVarLayout>(paramLayoutDecoration->getLayout());
            SLANG_ASSERT(paramLayout);

            legalizeEntryPointParameterForGLSL(&context, codeGenContext, func, pp, paramLayout);
        }

        // For geometry shaders, if none of the parameters carried an input
        // primitive type qualifier (`triangle`, `point`, `line`, etc.), default
        // to `triangle`. This must happen after all parameters have been
        // processed; otherwise, if the input primitive parameter appears after
        // another parameter, the default would be applied first and then clash
        // with the real qualifier.
        if (stage == Stage::Geometry &&
            !func->findDecoration<IRGeometryInputPrimitiveTypeDecoration>())
        {
            builder.addDecoration(func, kIROp_TriangleInputPrimitiveTypeDecoration);
        }

        // At this point we should have eliminated all uses of the
        // parameters of the entry block. Also, our control-flow
        // rules mean that the entry block cannot be the target
        // of any branches in the code, so there can't be
        // any control-flow ops that try to match the parameter
        // list.
        //
        // We can safely go through and destroy the parameters
        // themselves, and then clear out the parameter list.

        for (auto pp = firstBlock->getFirstParam(); pp;)
        {
            auto next = pp->getNextParam();
            pp->removeAndDeallocate();
            pp = next;
        }
        remapDebugVarArgIndices(func, originalParams.getArrayView());
    }

    // Finally, we need to patch up the type of the entry point,
    // because it is no longer accurate.

    IRFuncType* voidFuncType = builder.getFuncType(0, nullptr, builder.getVoidType());
    func->setFullType(voidFuncType);

    // TODO: we should technically be constructing
    // a new `EntryPointLayout` here to reflect
    // the way that things have been moved around.

    // Let's fix the size array type globals now that we know the maximum index
    {
        for (const auto& [_, value] : context.systemNameToGlobalMap)
        {
            auto type = value.globalParam->getDataType();

            // Strip ptr if there is one.
            auto ptrType = as<IRPtrTypeBase>(type);
            if (ptrType)
            {
                type = ptrType->getValueType();
            }

            // Get the array type
            auto arrayType = as<IRArrayType>(type);
            if (!arrayType)
            {
                continue;
            }

            // Get the element type
            auto elementType = arrayType->getElementType();

            // Create an new array type
            auto elementCountInst = builder.getIntValue(builder.getIntType(), value.maxIndex + 1);
            IRType* sizedArrayType = builder.getArrayType(elementType, elementCountInst);

            // Re-add ptr if there was one on the input
            if (ptrType)
            {
                sizedArrayType = builder.getPtrType(sizedArrayType, ptrType);
            }

            // Change the globals type
            value.globalParam->setFullType(sizedArrayType);
        }
    }

    // Some system value vars can't be mapped 1:1 to a GLSL/Vulkan builtin,
    // for example, SV_InstanceID should map to gl_InstanceIndex - gl_BaseInstance,
    // we will replace these builtins with additional compute logic here.
    legalizeTargetBuiltinVar(context);
}

void decorateModuleWithSPIRVVersion(IRModule* module, SemanticVersion spirvVersion)
{
    CapabilityName atom = CapabilityName::_spirv_1_0;
    switch (spirvVersion.m_major)
    {
    case 1:
        {
            switch (spirvVersion.m_minor)
            {
            case 0:
                atom = CapabilityName::_spirv_1_0;
                break;
            case 1:
                atom = CapabilityName::_spirv_1_1;
                break;
            case 2:
                atom = CapabilityName::_spirv_1_2;
                break;
            case 3:
                atom = CapabilityName::_spirv_1_3;
                break;
            case 4:
                atom = CapabilityName::_spirv_1_4;
                break;
            case 5:
                atom = CapabilityName::_spirv_1_5;
                break;
            case 6:
                atom = CapabilityName::_spirv_1_6;
                break;
            default:
                SLANG_UNEXPECTED("Unknown SPIRV version");
            }
            break;
        }
    }
    IRBuilder builder(module);
    builder.addRequireCapabilityAtomDecoration(module->getModuleInst(), atom);
}

void legalizeEntryPointsForGLSL(
    IRModule* module,
    Session* session,
    const List<IRFunc*>& funcs,
    CodeGenContext* context,
    ShaderExtensionTracker* glslExtensionTracker)
{
    for (auto func : funcs)
    {
        legalizeEntryPointForGLSL(session, module, func, context, glslExtensionTracker);
    }

    assignRayPayloadHitObjectAttributeLocations(module);

    decorateModuleWithSPIRVVersion(module, glslExtensionTracker->getSPIRVVersion());
}

// Rewrite a single `switch` on a `bool` condition into the equivalent integer switch:
// cast the condition bool->int (Khronos emitters lower this to an OpSelect) and replace
// each case value with the matching `IRIntLit` (`true`->1, `false`->0).
//
// A case value on a bool-conditioned switch is a canonical `IRBoolLit`, whether written
// literally (`case true:`/`case false:`) or produced by a `switch` on an `enum : bool` (whose
// labels `lowerEnumType` canonicalizes from the enum type to `IRBoolLit`).
static void legalizeBoolSwitch(IRSwitch* switchInst)
{
    if (!as<IRBoolType>(switchInst->getCondition()->getDataType()))
        return;

    IRBuilder builder(switchInst);
    auto intType = builder.getIntType();

    builder.setInsertBefore(switchInst);
    auto intCondition = builder.emitCast(intType, switchInst->getCondition());
    switchInst->condition.set(intCondition);

    for (UInt i = 0; i < switchInst->getCaseCount(); i++)
    {
        auto caseConstant = as<IRBoolLit>(switchInst->getCaseValue(i));
        SLANG_RELEASE_ASSERT(caseConstant);
        auto intLit = builder.getIntValue(intType, caseConstant->value.intVal != 0 ? 1 : 0);
        switchInst->getCaseValueUse(i)->set(intLit);
    }
}

void legalizeBoolSwitchForTargetsRequiringIntSwitch(IRModule* module)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        auto func = as<IRGlobalValueWithCode>(globalInst);
        if (!func)
            continue;
        for (auto block : func->getBlocks())
        {
            if (auto switchInst = as<IRSwitch>(block->getTerminator()))
                legalizeBoolSwitch(switchInst);
        }
    }
}

void legalizeConstantBufferLoadForGLSL(IRModule* module)
{
    // Constant buffers and parameter blocks are represented as `uniform` blocks
    // in GLSL. These uniform blocks can't be used directly as a value of the underlying
    // struct type. If we see a direct load of the constant buffer pointer,
    // we need to replace it with a `MakeStruct` inst where each field is separately
    // loaded.
    IRBuilder builder(module);
    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto func = as<IRGlobalValueWithCode>(globalInst))
        {
            for (auto block : func->getBlocks())
            {
                for (auto inst = block->getFirstInst(); inst;)
                {
                    auto load = as<IRLoad>(inst);
                    inst = inst->next;
                    if (!load)
                        continue;
                    auto bufferType = load->getPtr()->getDataType();
                    if (as<IRConstantBufferType>(bufferType) ||
                        as<IRParameterBlockType>(bufferType))
                    {
                        auto parameterGroupType = as<IRUniformParameterGroupType>(bufferType);
                        auto elementType = as<IRStructType>(parameterGroupType->getElementType());
                        if (!elementType)
                            continue;
                        List<IRInst*> elements;
                        builder.setInsertBefore(load);
                        for (auto field : elementType->getFields())
                        {
                            auto fieldAddr = builder.emitFieldAddress(
                                builder.getPtrType(field->getFieldType()),
                                load->getPtr(),
                                field->getKey());
                            auto fieldValue = builder.emitLoad(field->getFieldType(), fieldAddr);
                            elements.add(fieldValue);
                        }
                        auto makeStruct = builder.emitMakeStruct(
                            elementType,
                            elements.getCount(),
                            elements.getBuffer());
                        load->replaceUsesWith(makeStruct);
                        load->removeAndDeallocate();
                    }
                }
            }
        }
    }
}


void legalizeDispatchMeshPayloadForGLSL(IRModule* module)
{
    // Find out DispatchMesh function
    IRGlobalValueWithCode* dispatchMeshFunc = nullptr;
    for (const auto globalInst : module->getGlobalInsts())
    {
        if (const auto func = as<IRGlobalValueWithCode>(globalInst))
        {
            if (const auto dec = func->findDecoration<IRKnownBuiltinDecoration>())
            {
                if (dec->getName() == KnownBuiltinDeclName::DispatchMesh)
                {
                    SLANG_ASSERT(!dispatchMeshFunc && "Multiple DispatchMesh functions found");
                    dispatchMeshFunc = func;
                }
            }
        }
    }

    if (!dispatchMeshFunc)
        return;

    IRBuilder builder{module};
    builder.setInsertBefore(dispatchMeshFunc);

    // We'll rewrite the calls to call EmitMeshTasksEXT
    traverseUses(
        dispatchMeshFunc,
        [&](const IRUse* use)
        {
            if (const auto call = as<IRCall>(use->getUser()))
            {
                SLANG_ASSERT(call->getArgCount() == 4);
                const auto payload = call->getArg(3);

                const auto payloadPtrType =
                    composeGetters<IRPtrTypeBase>(payload, &IRInst::getDataType);
                SLANG_ASSERT(payloadPtrType);
                const auto payloadType = payloadPtrType->getValueType();
                SLANG_ASSERT(payloadType);

                const bool isGroupsharedGlobal =
                    payload->getParent() == module->getModuleInst() &&
                    composeGetters<IRGroupSharedRate>(payload, &IRInst::getRate);
                if (isGroupsharedGlobal)
                {
                    // If it's a groupshared global, then we put it in the address
                    // space we know to emit as taskPayloadSharedEXT instead (or
                    // naturally fall through correctly for SPIR-V emit)
                    //
                    // Keep it as a groupshared rate qualified type so we don't
                    // miss out on any further legalization requirement or
                    // optimization opportunities.
                    const auto payloadSharedPtrType = builder.getRateQualifiedType(
                        builder.getGroupSharedRate(),
                        builder.getPtrType(
                            payloadPtrType->getOp(),
                            payloadPtrType->getValueType(),
                            AddressSpace::TaskPayloadWorkgroup,
                            payloadPtrType->getDataLayout()));
                    payload->setFullType(payloadSharedPtrType);
                }
                else
                {
                    // ...
                    // If it's not a groupshared global, then create such a
                    // parameter and store into the value being passed to this
                    // call.
                    builder.setInsertInto(module->getModuleInst());
                    const auto v =
                        builder.createGlobalVar(payloadType, AddressSpace::TaskPayloadWorkgroup);
                    v->setFullType(builder.getRateQualifiedType(
                        builder.getGroupSharedRate(),
                        v->getFullType()));

                    // Add a name hint to the global variable for debuginfo.
                    // Use a distinctive name to avoid confusion with the user's local variable.
                    builder.addNameHintDecoration(v, toSlice("__EmitMeshTasks_Payload"));

                    builder.setInsertBefore(call);
                    builder.emitStore(v, builder.emitLoad(payload));

                    // Then, make sure that it's this new global which is being
                    // passed into the call to DispatchMesh, this is unimportant
                    // for GLSL which ignores such a parameter, but the SPIR-V
                    // backend depends on it being the global
                    call->getArgs()[3].set(v);
                }
            }
        });
}

void legalizeDynamicResourcesForGLSL(IRModule* module, CodeGenContext* context)
{
    List<IRInst*> toRemove;

    // At this stage, we can safely remove the generic `getDescriptorFromHandle` function
    // despite it being marked `export`.
    for (auto inst : module->getGlobalInsts())
    {
        if (auto genFunc = as<IRGeneric>(inst))
        {
            if (!genFunc->hasUses())
            {
                toRemove.add(genFunc);
            }
        }
    }
    for (auto inst : toRemove)
    {
        inst->removeAndDeallocate();
    }

    for (auto inst : module->getGlobalInsts())
    {
        auto param = as<IRGlobalParam>(inst);

        if (!param)
            continue;

        // We are only interested in parameters involving `DynamicResource`, or arrays of it.
        auto arrayType = as<IRArrayTypeBase>(param->getDataType());
        auto type = arrayType ? arrayType->getElementType() : param->getDataType();

        if (!as<IRDynamicResourceType>(type))
            continue;

        Dictionary<IRType*, IRGlobalParam*> aliasedParams;
        IRBuilder builder(module);

        auto getAliasedParam = [&](IRType* type)
        {
            IRGlobalParam* newParam;

            if (!aliasedParams.tryGetValue(type, newParam))
            {
                newParam = builder.createGlobalParam(type);

                for (auto decoration : param->getDecorations())
                    cloneDecoration(decoration, newParam);

                aliasedParams[type] = newParam;
            }
            return newParam;
        };

        // Try to rewrite all uses leading to `CastDynamicResource`.
        // Later, we will diagnose an error if the parameter still has uses.
        traverseUsers(
            param,
            [&](IRInst* user)
            {
                if (user->getOp() == kIROp_CastDynamicResource && !arrayType)
                {
                    builder.setInsertBefore(user);

                    user->replaceUsesWith(getAliasedParam(user->getDataType()));
                    user->removeAndDeallocate();
                }
                else if (user->getOp() == kIROp_GetElement && arrayType)
                {
                    traverseUsers(
                        user,
                        [&](IRInst* elementUser)
                        {
                            if (elementUser->getOp() == kIROp_CastDynamicResource)
                            {
                                builder.setInsertBefore(elementUser);

                                auto paramType = builder.getArrayTypeBase(
                                    arrayType->getOp(),
                                    elementUser->getDataType(),
                                    arrayType->getElementCount());

                                auto newAccess = builder.emitElementExtract(
                                    paramType->getElementType(),
                                    getAliasedParam(paramType),
                                    user->getOperand(1));

                                elementUser->replaceUsesWith(newAccess);
                                elementUser->removeAndDeallocate();
                            }
                        });

                    if (!user->hasUses())
                    {
                        user->removeAndDeallocate();
                    }
                }
            });
        toRemove.add(param);
    }

    // Remove unused parameters later to avoid invalidating iterator.
    for (auto param : toRemove)
    {
        if (!param->hasUses())
        {
            param->removeAndDeallocate();
        }
        else
        {
            context->getSink()->diagnose(Diagnostics::AmbiguousReferenceIr{
                .inst = param,
                .location = param->firstUse->getUser()->sourceLoc});
        }
    }
}

} // namespace Slang
