
#include "slang-reflection-json.h"

#include "core/slang-blob.h"
#include "core/slang-string-util.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "slang/ast/slang-ast-support-types.h"


template<typename T>
struct Range
{
public:
    Range(T begin, T end)
        : m_begin(begin), m_end(end)
    {
    }

    struct Iterator
    {
    public:
        explicit Iterator(T value)
            : m_value(value)
        {
        }

        T operator*() const { return m_value; }
        void operator++() { m_value++; }

        bool operator!=(Iterator const& other) { return m_value != other.m_value; }

    private:
        T m_value;
    };

    Iterator begin() const { return Iterator(m_begin); }
    Iterator end() const { return Iterator(m_end); }

private:
    T m_begin;
    T m_end;
};

template<typename T>
Range<T> makeRange(T begin, T end)
{
    return Range<T>(begin, end);
}

template<typename T>
Range<T> makeRange(T end)
{
    return Range<T>(T(0), end);
}

namespace Slang
{

namespace
{
// Small helper class to avoid recursing into the same type more than once on the active path.
// When emitting a struct the struct type gets stored in the ReflectionTracker to avoid
// infinite recursion in the case that the struct stores a pointer to itself.
class ReflectionTracker
{
public:
    void recordVisitedType(slang::TypeReflection* type) { m_visitedTypes.add(type); }

    [[nodiscard]] bool canRecurseIntoType(slang::TypeReflection* type) const
    {
        return !m_visitedTypes.contains(type);
    }

private:
    HashSet<slang::TypeReflection*> m_visitedTypes;
};
} // namespace

static void emitReflectionVarInfoJSON(
    PrettyWriter& writer,
    slang::VariableReflection* var,
    ReflectionTracker& reflectionTracker);
static void emitReflectionTypeLayoutJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* type,
    ReflectionTracker& reflectionTracker);
static void emitReflectionMissingTypeLayoutJSON(PrettyWriter& writer);
static void emitReflectionTypeJSON(
    PrettyWriter& writer,
    slang::TypeReflection* type,
    ReflectionTracker& reflectionTracker);
static slang::ShaderReflection* g_inProgramLayout = nullptr;

static void emitReflectionSize(PrettyWriter& writer, size_t size)
{
    size == SLANG_UNBOUNDED_SIZE ? writer << "\"unbounded\""
    : size == SLANG_UNKNOWN_SIZE ? writer << "\"unknown\""
                                 : writer << (uint64_t)size;
}

// Single source of truth for the JSON spelling of a layout unit, so binding/offset and size
// printing name a given unit identically.
static UnownedStringSlice getReflectionParameterCategoryName(SlangParameterCategory category)
{
    switch (category)
    {
#define CASE(NAME, KIND)                  \
    case SLANG_PARAMETER_CATEGORY_##NAME: \
        return toSlice(#KIND)
        CASE(UNIFORM, uniform);
        CASE(CONSTANT_BUFFER, constantBuffer);
        CASE(SHADER_RESOURCE, shaderResource);
        CASE(UNORDERED_ACCESS, unorderedAccess);
        CASE(VARYING_INPUT, varyingInput);
        CASE(VARYING_OUTPUT, varyingOutput);
        CASE(SAMPLER_STATE, samplerState);
        CASE(PUSH_CONSTANT_BUFFER, pushConstantBuffer);
        CASE(DESCRIPTOR_TABLE_SLOT, descriptorTableSlot);
        CASE(SPECIALIZATION_CONSTANT, specializationConstant);
        CASE(MIXED, mixed);
        CASE(REGISTER_SPACE, registerSpace);
        CASE(SUB_ELEMENT_REGISTER_SPACE, subElementRegisterSpace);
        CASE(GENERIC, generic);
        CASE(RAY_PAYLOAD, rayPayload);
        CASE(HIT_ATTRIBUTES, hitAttributes);
        CASE(CALLABLE_PAYLOAD, callablePayload);
        CASE(SHADER_RECORD, shaderRecord);
        CASE(EXISTENTIAL_TYPE_PARAM, existentialTypeParam);
        CASE(EXISTENTIAL_OBJECT_PARAM, existentialObjectParam);
        CASE(SUBPASS, inputAttachmentIndex);
        CASE(METAL_ARGUMENT_BUFFER_ELEMENT, metalArgumentBufferElement);
        CASE(METAL_ATTRIBUTE, metalAttribute);
        CASE(METAL_PAYLOAD, metalPayload);
#undef CASE

    default:
        SLANG_ASSERT(!"unhandled case");
        return toSlice("unknown");
    }
}

static void emitReflectionVarBindingInfoJSON(
    PrettyWriter& writer,
    SlangParameterCategory category,
    SlangUInt index,
    SlangUInt count,
    SlangUInt stride,
    SlangUInt space = 0)
{
    if (category == SLANG_PARAMETER_CATEGORY_UNIFORM)
    {
        writer << "\"kind\": \"";
        writer.write(getReflectionParameterCategoryName(category));
        writer << "\", ";
        writer << "\"offset\": ";
        emitReflectionSize(writer, index);
        writer << ", ";
        writer << "\"size\": ";
        emitReflectionSize(writer, count);
        writer << ", ";
        writer << "\"elementStride\": ";
        emitReflectionSize(writer, stride);
    }
    else
    {
        writer << "\"kind\": \"";
        writer.write(getReflectionParameterCategoryName(category));
        writer << "\"";
        if (space && category != SLANG_PARAMETER_CATEGORY_REGISTER_SPACE)
        {
            writer << ", ";
            writer << "\"space\": ";
            emitReflectionSize(writer, space);
        }
        writer << ", ";
        writer << "\"index\": ";
        emitReflectionSize(writer, index);
        if (count != 1)
        {
            writer << ", ";
            writer << "\"count\": ";
            emitReflectionSize(writer, count);
        }
    }
}

static void emitReflectionVarBindingInfoJSON(
    PrettyWriter& writer,
    slang::VariableLayoutReflection* var,
    SlangCompileRequest* request = nullptr,
    int entryPointIndex = -1)
{
    auto stage = var->getStage();
    if (stage != SLANG_STAGE_NONE)
    {
        writer.maybeComma();
        char const* stageName = "UNKNOWN";
        switch (stage)
        {
        case SLANG_STAGE_VERTEX:
            stageName = "vertex";
            break;
        case SLANG_STAGE_HULL:
            stageName = "hull";
            break;
        case SLANG_STAGE_DOMAIN:
            stageName = "domain";
            break;
        case SLANG_STAGE_GEOMETRY:
            stageName = "geometry";
            break;
        case SLANG_STAGE_FRAGMENT:
            stageName = "fragment";
            break;
        case SLANG_STAGE_COMPUTE:
            stageName = "compute";
            break;
        case SLANG_STAGE_MESH:
            stageName = "mesh";
            break;
        case SLANG_STAGE_AMPLIFICATION:
            stageName = "amplification";
            break;
        case SLANG_STAGE_NODE:
            stageName = "node";
            break;

        default:
            break;
        }

        writer << "\"stage\": \"" << stageName << "\"";
    }

    auto typeLayout = var->getTypeLayout();
    auto categoryCount = var->getCategoryCount();

    if (categoryCount)
    {
        writer.maybeComma();
        if (categoryCount != 1)
        {
            writer << "\"bindings\": [\n";
        }
        else
        {
            writer << "\"binding\": ";
        }
        writer.indent();

        for (uint32_t cc = 0; cc < categoryCount; ++cc)
        {
            auto category = SlangParameterCategory(var->getCategoryByIndex(cc));
            auto index = var->getOffset(category);
            auto space = var->getBindingSpace(category);
            auto count = typeLayout->getSize(category);
            auto elementStride = typeLayout->getElementStride(category);

            // Query the paramater usage for the specified entry point.
            // Note: both `request` and `entryPointIndex` may be invalid here, but that should just
            // make the function return a failure.
            bool used = false;
            bool usedAvailable = spIsParameterLocationUsed(
                                     request,
                                     entryPointIndex,
                                     0,
                                     category,
                                     space,
                                     index,
                                     used) == SLANG_OK;

            if (cc != 0)
                writer << ",\n";

            writer << "{";

            emitReflectionVarBindingInfoJSON(writer, category, index, count, elementStride, space);

            if (usedAvailable)
            {
                writer << ", \"used\": ";
                writer << used;
            }

            writer << "}";
        }

        writer.dedent();
        if (categoryCount != 1)
        {
            writer << "\n]";
        }
    }

    if (auto semanticName = var->getSemanticName())
    {
        writer.maybeComma();
        writer << "\"semanticName\": ";
        writer.writeEscapedString(UnownedStringSlice(semanticName));

        if (auto semanticIndex = var->getSemanticIndex())
        {
            writer.maybeComma();
            writer << "\"semanticIndex\": " << int(semanticIndex);
        }
    }

    if (auto format = var->getImageFormat())
    {
        writer.maybeComma();
        auto formatName = getImageFormatInfo((Slang::ImageFormat)format).name;
        writer << "\"format\": \"";
        writer << formatName;
        writer << "\"";
    }
}

// Get a type's full name, for example `Wrapper<uint>` or `vector<float,3>`, as
// `TypeReflection::getFullName` prints it. The full name distinguishes instantiations of a
// generic type that share the same base name, and gives the built-in composite and resource
// types (which have no declared name at all) a stable spelling.
//
// `getFullName` only fails for a null type, and every caller passes a non-null one: the
// layouts the two wrappers open all have types (the one layout without a type is the
// `{"kind": "None"}` placeholder, which `emitReflectionMissingTypeLayoutJSON` emits
// without calling the wrappers), and a pointer's pointee always exists. The precondition
// is asserted rather than silently fabricating an empty name.
static String getTypeFullName(slang::TypeReflection* type)
{
    SLANG_ASSERT(type);
    ComPtr<ISlangBlob> blob;
    SlangResult const result = type->getFullName(blob.writeRef());
    SLANG_RELEASE_ASSERT(SLANG_SUCCEEDED(result));
    return StringUtil::getString(blob);
}

// Emit the `fullName` key with a type's full name, for a type object opened by
// `emitReflectionTypeJSON` / `emitReflectionTypeLayoutJSON`, both of which call this before
// any per-kind field — an order the reflection filecheck pins rely on. Every type object
// carries the field except the `{"kind": "None"}` placeholder emitted for a type layout
// that does not exist, which names no type.
static void emitReflectionFullNameInfoJSON(PrettyWriter& writer, slang::TypeReflection* type)
{
    auto fullName = getTypeFullName(type);
    writer.maybeComma();
    writer << "\"fullName\": ";
    writer.writeEscapedString(fullName.getUnownedSlice());
}

static void emitReflectionNameInfoJSON(PrettyWriter& writer, char const* name)
{
    // TODO: deal with escaping special characters if/when needed
    writer << "\"name\": ";
    writer.writeEscapedString(UnownedStringSlice(name));
}

static void emitUserAttributes(PrettyWriter& writer, slang::VariableReflection* var);

static void emitReflectionModifierInfoJSON(PrettyWriter& writer, slang::VariableReflection* var)
{
    if (var->findModifier(slang::Modifier::Shared))
    {
        writer.maybeComma();
        writer << "\"shared\": true";
    }

    emitUserAttributes(writer, var);
}

static void emitUserAttributeJSON(PrettyWriter& writer, slang::UserAttribute* userAttribute)
{
    writer << "{\n";
    writer.indent();
    writer << "\"name\": \"";
    writer.write(userAttribute->getName());
    writer << "\",\n";
    writer << "\"arguments\": [\n";
    writer.indent();
    for (unsigned int i = 0; i < userAttribute->getArgumentCount(); i++)
    {
        int intVal;
        float floatVal;
        size_t bufSize = 0;
        if (i > 0)
            writer << ",\n";
        if (SLANG_SUCCEEDED(userAttribute->getArgumentValueInt(i, &intVal)))
        {
            writer << intVal;
        }
        else if (SLANG_SUCCEEDED(userAttribute->getArgumentValueFloat(i, &floatVal)))
        {
            writer << floatVal;
        }
        else if (auto str = userAttribute->getArgumentValueString(i, &bufSize))
        {
            writer.writeEscapedString(UnownedStringSlice(str, bufSize));
        }
        else
            writer << "\"invalid value\"";
    }
    writer.dedent();
    writer << "\n]\n";
    writer.dedent();
    writer << "}";
}

static void emitUserAttributes(PrettyWriter& writer, slang::TypeReflection* type)
{
    auto attribCount = type->getUserAttributeCount();
    if (attribCount)
    {
        writer << ",\n\"userAttribs\": [\n";
        writer.indent();
        for (unsigned int i = 0; i < attribCount; i++)
        {
            if (i > 0)
                writer << ",\n";
            auto attrib = type->getUserAttributeByIndex(i);
            emitUserAttributeJSON(writer, attrib);
        }
        writer.dedent();
        writer << "\n]";
    }
}
static void emitUserAttributes(PrettyWriter& writer, slang::VariableReflection* var)
{
    auto attribCount = var->getUserAttributeCount();
    if (attribCount)
    {
        writer << ",\n\"userAttribs\": [\n";
        writer.indent();
        for (unsigned int i = 0; i < attribCount; i++)
        {
            if (i > 0)
                writer << ",\n";
            auto attrib = var->getUserAttributeByIndex(i);
            emitUserAttributeJSON(writer, attrib);
        }
        writer.dedent();
        writer << "\n]";
    }
}
static void emitUserAttributes(PrettyWriter& writer, slang::FunctionReflection* func)
{
    auto attribCount = func->getUserAttributeCount();
    if (attribCount)
    {
        writer << ",\n\"userAttribs\": [\n";
        writer.indent();
        for (unsigned int i = 0; i < attribCount; i++)
        {
            if (i > 0)
                writer << ",\n";
            auto attrib = func->getUserAttributeByIndex(i);
            emitUserAttributeJSON(writer, attrib);
        }
        writer.dedent();
        writer << "\n]";
    }
}

static slang::TypeLayoutReflection* maybeChangeTypeLayoutToAgumentBufferTier2(
    slang::VariableLayoutReflection* varLayout)
{
    if (varLayout->getCategoryCount() != 0)
    {
        for (unsigned int categoryIdx = 0; categoryIdx < varLayout->getCategoryCount();
             categoryIdx++)
        {
            auto category = varLayout->getCategoryByIndex(categoryIdx);
            if (category == slang::MetalArgumentBufferElement)
            {
                return g_inProgramLayout->getTypeLayout(
                    varLayout->getTypeLayout()->getType(),
                    slang::LayoutRules::MetalArgumentBufferTier2);
            }
        }
    }
    return nullptr;
}

static void emitReflectionVarLayoutJSON(
    PrettyWriter& writer,
    slang::VariableLayoutReflection* var,
    ReflectionTracker& reflectionTracker)
{
    writer << "{\n";
    writer.indent();

    CommaTrackerRAII commaTracker(writer);

    if (auto name = var->getName())
    {
        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, name);
    }

    writer.maybeComma();
    writer << "\"type\": ";
    if (auto newTypeLayout = maybeChangeTypeLayoutToAgumentBufferTier2(var))
    {
        emitReflectionTypeLayoutJSON(writer, newTypeLayout, reflectionTracker);
    }
    else
    {
        emitReflectionTypeLayoutJSON(writer, var->getTypeLayout(), reflectionTracker);
    }

    if (auto variable = var->getVariable())
    {
        emitReflectionModifierInfoJSON(writer, variable);
    }

    emitReflectionVarBindingInfoJSON(writer, var);
    writer.dedent();
    writer << "\n}";
}

static void emitReflectionScalarTypeInfoJSON(PrettyWriter& writer, SlangScalarType scalarType)
{
    writer << "\"scalarType\": \"";
    switch (scalarType)
    {
    default:
        writer << "unknown";
        SLANG_ASSERT(!"unhandled case");
        break;
#define CASE(TAG, ID)                                                          \
    case static_cast<SlangScalarType>(slang::TypeReflection::ScalarType::TAG): \
        writer.write(toSlice(#ID));                                            \
        break
        CASE(Void, void);
        CASE(Bool, bool);

        CASE(Int8, int8);
        CASE(UInt8, uint8);
        CASE(Int16, int16);
        CASE(UInt16, uint16);
        CASE(Int32, int32);
        CASE(UInt32, uint32);
        CASE(Int64, int64);
        CASE(UInt64, uint64);

        CASE(Float16, float16);
        CASE(Float32, float32);
        CASE(Float64, float64);
        CASE(IntPtr, intptr);
        CASE(UIntPtr, uintptr);
        CASE(BFloat16, bfloat16);
        CASE(FloatE4M3, float_e4m3);
        CASE(FloatE5M2, float_e5m2);
#undef CASE
    }
    writer << "\"";
}

static void emitReflectionResourceTypeBaseInfoJSON(
    PrettyWriter& writer,
    slang::TypeReflection* type)
{
    auto shape = type->getResourceShape();
    auto access = type->getResourceAccess();
    writer.maybeComma();
    writer << "\"kind\": \"resource\"";
    writer.maybeComma();
    writer << "\"baseShape\": \"";
    switch (shape & SLANG_RESOURCE_BASE_SHAPE_MASK)
    {
    default:
        writer << "unknown";
        SLANG_ASSERT(!"unhandled case");
        break;

#define CASE(SHAPE, NAME)             \
    case SLANG_##SHAPE:               \
        writer.write(toSlice(#NAME)); \
        break
        CASE(TEXTURE_1D, texture1D);
        CASE(TEXTURE_2D, texture2D);
        CASE(TEXTURE_3D, texture3D);
        CASE(TEXTURE_CUBE, textureCube);
        CASE(TEXTURE_BUFFER, textureBuffer);
        CASE(STRUCTURED_BUFFER, structuredBuffer);
        CASE(BYTE_ADDRESS_BUFFER, byteAddressBuffer);
        CASE(ACCELERATION_STRUCTURE, accelerationStructure);
        CASE(TEXTURE_SUBPASS, subpassInput);
#undef CASE
    }
    writer << "\"";
    if (shape & SLANG_TEXTURE_ARRAY_FLAG)
    {
        writer.maybeComma();
        writer << "\"array\": true";
    }
    if (shape & SLANG_TEXTURE_MULTISAMPLE_FLAG)
    {
        writer.maybeComma();
        writer << "\"multisample\": true";
    }
    if (shape & SLANG_TEXTURE_FEEDBACK_FLAG)
    {
        writer.maybeComma();
        writer << "\"feedback\": true";
    }
    if (shape & SLANG_TEXTURE_COMBINED_FLAG)
    {
        writer.maybeComma();
        writer << "\"combined\": true";
    }

    if (access != SLANG_RESOURCE_ACCESS_READ)
    {
        writer.maybeComma();
        writer << "\"access\": \"";
        switch (access)
        {
        default:
            writer << "unknown";
            SLANG_ASSERT(!"unhandled case");
            break;

        case SLANG_RESOURCE_ACCESS_READ:
            break;
        case SLANG_RESOURCE_ACCESS_WRITE:
            writer << "write";
            break;
        case SLANG_RESOURCE_ACCESS_READ_WRITE:
            writer << "readWrite";
            break;
        case SLANG_RESOURCE_ACCESS_RASTER_ORDERED:
            writer << "rasterOrdered";
            break;
        case SLANG_RESOURCE_ACCESS_APPEND:
            writer << "append";
            break;
        case SLANG_RESOURCE_ACCESS_CONSUME:
            writer << "consume";
            break;
        case SLANG_RESOURCE_ACCESS_FEEDBACK:
            writer << "feedback";
            break;
        }
        writer << "\"";
    }
}

static void emitReflectionTypeInfoJSON(
    PrettyWriter& writer,
    slang::TypeReflection* type,
    ReflectionTracker& reflectionTracker)
{
    auto kind = type->getKind();
    switch (kind)
    {
    case slang::TypeReflection::Kind::SamplerState:
        writer.maybeComma();
        writer << "\"kind\": \"samplerState\"";
        break;

    case slang::TypeReflection::Kind::Resource:
        {
            emitReflectionResourceTypeBaseInfoJSON(writer, type);

            // TODO: We should really print the result type for all resource
            // types, but current test output depends on the old behavior, so
            // we only add result type output for structured buffers at first.
            //
            auto shape = type->getResourceShape();
            switch (shape & SLANG_RESOURCE_BASE_SHAPE_MASK)
            {
            default:
                break;

            case SLANG_STRUCTURED_BUFFER:
            case SLANG_TEXTURE_BUFFER:
            case SLANG_TEXTURE_1D:
            case SLANG_TEXTURE_2D:
            case SLANG_TEXTURE_3D:
            case SLANG_TEXTURE_CUBE:
            case SLANG_TEXTURE_SUBPASS:
                if (auto resultType = type->getResourceResultType())
                {
                    writer.maybeComma();
                    writer << "\"resultType\": ";
                    emitReflectionTypeJSON(writer, resultType, reflectionTracker);
                }
                break;
            }
        }
        break;

    case slang::TypeReflection::Kind::ConstantBuffer:
        writer.maybeComma();
        writer << "\"kind\": \"constantBuffer\"";
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::ParameterBlock:
        writer.maybeComma();
        writer << "\"kind\": \"parameterBlock\"";
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::TextureBuffer:
        writer.maybeComma();
        writer << "\"kind\": \"textureBuffer\"";
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::ShaderStorageBuffer:
        writer.maybeComma();
        writer << "\"kind\": \"shaderStorageBuffer\"";
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::Scalar:
        writer.maybeComma();
        writer << "\"kind\": \"scalar\"";
        writer.maybeComma();
        emitReflectionScalarTypeInfoJSON(writer, SlangScalarType(type->getScalarType()));
        break;

    case slang::TypeReflection::Kind::Vector:
        writer.maybeComma();
        writer << "\"kind\": \"vector\"";
        writer.maybeComma();
        writer << "\"elementCount\": ";
        emitReflectionSize(writer, type->getElementCount());
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::Matrix:
        writer.maybeComma();
        writer << "\"kind\": \"matrix\"";
        writer.maybeComma();
        writer << "\"rowCount\": ";
        writer << type->getRowCount();
        writer.maybeComma();
        writer << "\"columnCount\": ";
        writer << type->getColumnCount();
        writer.maybeComma();
        writer << "\"elementType\": ";
        emitReflectionTypeJSON(writer, type->getElementType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::Array:
        {
            auto arrayType = type;
            writer.maybeComma();
            writer << "\"kind\": \"array\"";
            writer.maybeComma();
            writer << "\"elementCount\": ";
            emitReflectionSize(writer, arrayType->getElementCount());
            writer.maybeComma();
            writer << "\"elementType\": ";
            emitReflectionTypeJSON(writer, arrayType->getElementType(), reflectionTracker);
        }
        break;
    case slang::TypeReflection::Kind::Pointer:
        {
            auto pointerType = type;
            writer.maybeComma();
            writer << "\"kind\": \"pointer\"";
            writer.maybeComma();
            writer << "\"targetType\": ";

            auto pointeeType = pointerType->getElementType();
            // The only places that open a type object with emitReflectionTypeJSON from
            // outside this walk's own recursion are the texture-like result types, the
            // feedback result types, and generic constraints — and none of them can
            // deliver a pointer: the result types are texel-constrained, constraints are
            // interface types, and structured buffers, whose elements are arbitrary
            // structs, are routed through the layout walk in
            // emitReflectionTypeLayoutKindInfoJSON. So no construct routes a pointer
            // here today, and this case — including its fallback — is currently
            // untestable; it stays so the switch remains total over Kind, with the
            // fallback mirroring the layout walk's: a pointee the ReflectionTracker
            // declines to expand is named by its full type name.
            if (reflectionTracker.canRecurseIntoType(pointeeType))
            {
                emitReflectionTypeJSON(writer, pointeeType, reflectionTracker);
            }
            else
            {
                auto fullName = getTypeFullName(pointeeType);
                writer.writeEscapedString(fullName.getUnownedSlice());
            }
        }
        break;

    case slang::TypeReflection::Kind::Struct:
        {
            writer.maybeComma();
            writer << "\"kind\": \"struct\"";
            writer.maybeComma();

            auto structType = type;
            reflectionTracker.recordVisitedType(structType);
            writer << "\"fields\": [\n";
            writer.indent();

            auto fieldCount = structType->getFieldCount();
            for (uint32_t ff = 0; ff < fieldCount; ++ff)
            {
                if (ff != 0)
                    writer << ",\n";
                emitReflectionVarInfoJSON(
                    writer,
                    structType->getFieldByIndex(ff),
                    reflectionTracker);
            }
            writer.dedent();
            writer << "\n]";
        }
        break;

    case slang::TypeReflection::Kind::GenericTypeParameter:
        writer.maybeComma();
        writer << "\"kind\": \"GenericTypeParameter\"";
        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, type->getName());
        break;
    case slang::TypeReflection::Kind::Interface:
        writer.maybeComma();
        writer << "\"kind\": \"Interface\"";
        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, type->getName());
        break;
    case slang::TypeReflection::Kind::Feedback:
        writer.maybeComma();
        writer << "\"kind\": \"Feedback\"";
        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, type->getName());
        break;
    case slang::TypeReflection::Kind::DynamicResource:
        writer.maybeComma();
        writer << "\"kind\": \"DynamicResource\"";
        break;
    case slang::TypeReflection::Kind::MeshOutput:
        writer.maybeComma();
        writer << "\"kind\": \"MeshOutput\"";
        break;
    case slang::TypeReflection::Kind::Specialized:
        writer.maybeComma();
        writer << "\"kind\": \"Specialized\"";
        break;
    case slang::TypeReflection::Kind::None:
        writer.maybeComma();
        writer << "\"kind\": \"None\"";
        break;
    default:
        SLANG_ASSERT(!"Unhandled type kind");
        writer.maybeComma();
        writer << "\"kind\": \"Unknown\"";
        break;
    }
    emitUserAttributes(writer, type);
}

static void emitReflectionParameterGroupTypeLayoutInfoJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* typeLayout,
    ReflectionTracker& reflectionTracker,
    const char* kind)
{
    // Go through the comma tracker so a key appended after this object (e.g. `sizes`) is
    // correctly separated.
    writer.maybeComma();
    writer << "\"kind\": \"";
    writer.write(kind);
    writer << "\"";

    writer << ",\n\"elementType\": ";

    if (auto newElementTypeLayout =
            maybeChangeTypeLayoutToAgumentBufferTier2(typeLayout->getElementVarLayout()))
    {
        // If we are in argument buffer tier 2, we need to use the new type layout
        // that has the correct binding information.
        emitReflectionTypeLayoutJSON(writer, newElementTypeLayout, reflectionTracker);
    }
    else
    {
        emitReflectionTypeLayoutJSON(writer, typeLayout->getElementTypeLayout(), reflectionTracker);
    }

    // Note: There is a subtle detail below when it comes to the
    // container/element variable layouts that get nested inside
    // a parameter group type layout.
    //
    // A top-level parameter group type layout like `ConstantBuffer<Foo>`
    // needs to store both information about the `ConstantBuffer` part of
    // things (e.g., it might consume 1 `binding`), as well as the `Foo`
    // part (e.g., it might consume 4 bytes plus 1 `binding`), and there
    // is offset information for each.
    //
    // The "element" part is easy: it is a variable layout for a variable
    // of type `Foo`. The actual variable will be null, but everything else
    // will be filled in as a client would expect.
    //
    // The "container" part is thornier: what should the type and type
    // layout of the "container" variable be? The obvious answer (which
    // the Slang reflection implementation uses today) is that the type
    // is the type of the parameter group itself (e.g., `ConstantBuffer<Foo>`),
    // and the layout is a dummy `TypeLayout` that just reflects the
    // resource usage of the "container" part of things.
    //
    // That means that at runtime the "container var layout" will have
    // a parameter group type (e.g., `TYPE_KIND_CONSTANT_BUFFER`)
    // but its type layotu will be a base `TypeLayout` and not a
    // `ParameterGroupLayout` (since that would introduce infinite regress).
    //
    // We thus have to guard here against the recursive path where
    // we are emitting reflection info for the "container" part of things.
    //
    // TODO: We should probably

    {
        CommaTrackerRAII commaTracker(writer);

        writer << ",\n\"containerVarLayout\": {\n";
        writer.indent();
        emitReflectionVarBindingInfoJSON(writer, typeLayout->getContainerVarLayout());
        writer.dedent();
        writer << "\n}";
    }

    writer << ",\n\"elementVarLayout\": ";
    emitReflectionVarLayoutJSON(writer, typeLayout->getElementVarLayout(), reflectionTracker);
}

static void emitReflectionTypeLayoutKindInfoJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* typeLayout,
    ReflectionTracker& reflectionTracker)
{
    switch (typeLayout->getKind())
    {
    default:
        emitReflectionTypeInfoJSON(writer, typeLayout->getType(), reflectionTracker);
        break;

    case slang::TypeReflection::Kind::Pointer:
        {
            auto valueTypeLayout = typeLayout->getElementTypeLayout();
            SLANG_ASSERT(valueTypeLayout);

            writer.maybeComma();
            writer << "\"kind\": \"pointer\"";
            writer.maybeComma();
            writer << "\"valueType\": ";

            auto valueType = valueTypeLayout->getType();
            // A pointee is only expanded when it is a struct the ReflectionTracker has not
            // visited yet; any other pointee is completely described by its full type name,
            // so `int* p` is emitted with "valueType": "int". This walk's policy is
            // narrower than the type walk in `emitReflectionTypeInfoJSON` (which expands
            // an unvisited pointee of any kind): layout objects are only worth expanding
            // for structs, whose fields carry layout.
            if (reflectionTracker.canRecurseIntoType(valueType) &&
                valueType->getKind() == slang::TypeReflection::Kind::Struct)
            {
                reflectionTracker.recordVisitedType(valueType);
                emitReflectionTypeLayoutJSON(
                    writer,
                    typeLayout->getElementTypeLayout(),
                    reflectionTracker);
            }
            else
            {
                auto fullName = getTypeFullName(valueType);
                writer.writeEscapedString(fullName.getUnownedSlice());
            }
        }
        break;
    case slang::TypeReflection::Kind::Array:
        {
            auto arrayTypeLayout = typeLayout;
            auto elementTypeLayout = arrayTypeLayout->getElementTypeLayout();
            writer.maybeComma();
            writer << "\"kind\": \"array\"";

            writer.maybeComma();
            writer << "\"elementCount\": ";
            emitReflectionSize(writer, arrayTypeLayout->getElementCount());

            writer.maybeComma();
            writer << "\"elementType\": ";
            emitReflectionTypeLayoutJSON(writer, elementTypeLayout, reflectionTracker);

            if (arrayTypeLayout->getSize(SLANG_PARAMETER_CATEGORY_UNIFORM) != 0)
            {
                writer.maybeComma();
                writer << "\"uniformStride\": ";
                emitReflectionSize(
                    writer,
                    arrayTypeLayout->getElementStride(SLANG_PARAMETER_CATEGORY_UNIFORM));
            }
        }
        break;

    case slang::TypeReflection::Kind::Struct:
        {
            auto structTypeLayout = typeLayout;
            reflectionTracker.recordVisitedType(structTypeLayout->getType());
            writer.maybeComma();
            writer << "\"kind\": \"struct\"";
            if (auto name = structTypeLayout->getName())
            {
                writer.maybeComma();
                emitReflectionNameInfoJSON(writer, name);
            }
            writer.maybeComma();
            writer << "\"fields\": [\n";
            writer.indent();

            auto fieldCount = structTypeLayout->getFieldCount();
            for (uint32_t ff = 0; ff < fieldCount; ++ff)
            {
                if (ff != 0)
                    writer << ",\n";
                emitReflectionVarLayoutJSON(
                    writer,
                    structTypeLayout->getFieldByIndex(ff),
                    reflectionTracker);
            }
            writer.dedent();
            writer << "\n]";
            emitUserAttributes(writer, structTypeLayout->getType());
        }
        break;

    case slang::TypeReflection::Kind::ConstantBuffer:
        emitReflectionParameterGroupTypeLayoutInfoJSON(
            writer,
            typeLayout,
            reflectionTracker,
            "constantBuffer");
        break;

    case slang::TypeReflection::Kind::OutputStream:
        emitReflectionParameterGroupTypeLayoutInfoJSON(
            writer,
            typeLayout,
            reflectionTracker,
            "outputStream");
        break;

    case slang::TypeReflection::Kind::ParameterBlock:
        emitReflectionParameterGroupTypeLayoutInfoJSON(
            writer,
            typeLayout,
            reflectionTracker,
            "parameterBlock");
        break;

    case slang::TypeReflection::Kind::TextureBuffer:
        emitReflectionParameterGroupTypeLayoutInfoJSON(
            writer,
            typeLayout,
            reflectionTracker,
            "textureBuffer");
        break;

    case slang::TypeReflection::Kind::ShaderStorageBuffer:
        writer.maybeComma();
        writer << "\"kind\": \"shaderStorageBuffer\"";

        writer.maybeComma();
        writer << "\"elementType\": ";
        if (auto elementTypeLayout = typeLayout->getElementTypeLayout())
            emitReflectionTypeLayoutJSON(writer, elementTypeLayout, reflectionTracker);
        else
            emitReflectionMissingTypeLayoutJSON(writer);
        break;
    case slang::TypeReflection::Kind::GenericTypeParameter:
        writer.maybeComma();
        writer << "\"kind\": \"GenericTypeParameter\"";

        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, typeLayout->getName());
        break;
    case slang::TypeReflection::Kind::Interface:
        writer.maybeComma();
        writer << "\"kind\": \"Interface\"";

        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, typeLayout->getName());
        break;

    case slang::TypeReflection::Kind::Resource:
        {
            // Some resource types (notably structured buffers)
            // encode layout information for their result/element
            // type, but others don't. We need to check for
            // the relevant cases here.
            //
            auto type = typeLayout->getType();
            auto shape = type->getResourceShape();

            const auto baseType = shape & SLANG_RESOURCE_BASE_SHAPE_MASK;

            if (baseType == SLANG_STRUCTURED_BUFFER)
            {
                emitReflectionResourceTypeBaseInfoJSON(writer, type);

                if (auto resultTypeLayout = typeLayout->getElementTypeLayout())
                {
                    writer.maybeComma();
                    writer << "\"resultType\": ";
                    emitReflectionTypeLayoutJSON(writer, resultTypeLayout, reflectionTracker);
                }
            }
            else if (shape & SLANG_TEXTURE_FEEDBACK_FLAG)
            {
                emitReflectionResourceTypeBaseInfoJSON(writer, type);

                if (auto resultType = typeLayout->getResourceResultType())
                {
                    writer.maybeComma();
                    writer << "\"resultType\": ";
                    emitReflectionTypeJSON(writer, resultType, reflectionTracker);
                }
            }
            else
            {
                emitReflectionTypeInfoJSON(writer, type, reflectionTracker);
            }
        }
        break;
    }
}

static void emitReflectionTypeLayoutSizeInfoJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* typeLayout)
{
    writer.maybeComma();
    writer << "\"sizes\": [\n";
    writer.indent();

    bool first = true;
    auto categoryCount = typeLayout->getCategoryCount();
    for (uint32_t cc = 0; cc < categoryCount; ++cc)
    {
        auto category = SlangParameterCategory(typeLayout->getCategoryByIndex(cc));
        auto size = typeLayout->getSize(category);
        if (size == 0)
            continue;

        if (!first)
            writer << ",\n";
        first = false;

        writer << "{";
        writer << "\"kind\": \"";
        writer.write(getReflectionParameterCategoryName(category));
        writer << "\", ";
        writer << "\"value\": ";
        emitReflectionSize(writer, size);
        if (category == SLANG_PARAMETER_CATEGORY_UNIFORM)
        {
            writer << ", ";
            writer << "\"alignment\": ";
            emitReflectionSize(writer, typeLayout->getAlignment(category));
        }
        writer << "}";
    }

    writer.dedent();
    writer << "\n]";
}

static void emitReflectionTypeLayoutInfoJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* typeLayout,
    ReflectionTracker& reflectionTracker)
{
    emitReflectionTypeLayoutKindInfoJSON(writer, typeLayout, reflectionTracker);
    emitReflectionTypeLayoutSizeInfoJSON(writer, typeLayout);
}

static void emitReflectionTypeLayoutJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* typeLayout,
    ReflectionTracker& reflectionTracker)
{
    CommaTrackerRAII commaTracker(writer);
    writer << "{\n";
    writer.indent();
    emitReflectionFullNameInfoJSON(writer, typeLayout->getType());
    emitReflectionTypeLayoutInfoJSON(writer, typeLayout, reflectionTracker);
    writer.dedent();
    writer << "\n}";
}

/// Emit the JSON for a type layout that does not exist, as `{"kind": "None", "sizes": []}`.
///
/// A GLSL `buffer` block that stays a storage buffer, as it does on SPIR-V and GLSL targets, has
/// no element type layout, so `getElementTypeLayout()` returns null for it. That is a valid answer
/// from the reflection API, and the JSON describes it as a layout of kind `None` with no sizes.
/// It is also the one layout-shaped object with no `fullName`: it names no type, so there is
/// nothing to name.
static void emitReflectionMissingTypeLayoutJSON(PrettyWriter& writer)
{
    CommaTrackerRAII commaTracker(writer);
    writer << "{\n";
    writer.indent();
    writer.maybeComma();
    writer << "\"kind\": \"None\"";
    writer.maybeComma();
    writer << "\"sizes\": [\n";
    writer.indent();
    writer.dedent();
    writer << "\n]";
    writer.dedent();
    writer << "\n}";
}

static void emitReflectionTypeJSON(
    PrettyWriter& writer,
    slang::TypeReflection* type,
    ReflectionTracker& reflectionTracker)
{
    CommaTrackerRAII commaTracker(writer);
    writer << "{\n";
    writer.indent();
    emitReflectionFullNameInfoJSON(writer, type);
    emitReflectionTypeInfoJSON(writer, type, reflectionTracker);
    writer.dedent();
    writer << "\n}";
}

static void emitReflectionVarInfoJSON(
    PrettyWriter& writer,
    slang::VariableReflection* var,
    ReflectionTracker& reflectionTracker)
{
    emitReflectionNameInfoJSON(writer, var->getName());

    emitReflectionModifierInfoJSON(writer, var);

    writer << ",\n";
    writer << "\"type\": ";
    emitReflectionTypeJSON(writer, var->getType(), reflectionTracker);
}

static void emitReflectionParamJSON(
    PrettyWriter& writer,
    slang::VariableLayoutReflection* param,
    ReflectionTracker& reflectionTracker)
{
    // TODO: This function is likely redundant with `emitReflectionVarLayoutJSON`
    // and we should try to collapse them into one.

    writer << "{\n";
    writer.indent();

    CommaTrackerRAII commaTracker(writer);

    if (auto name = param->getName())
    {
        writer.maybeComma();
        emitReflectionNameInfoJSON(writer, name);
    }

    if (auto var = param->getVariable())
    {
        emitReflectionModifierInfoJSON(writer, var);
    }

    emitReflectionVarBindingInfoJSON(writer, param);

    writer.maybeComma();
    writer << "\"type\": ";
    emitReflectionTypeLayoutJSON(writer, param->getTypeLayout(), reflectionTracker);

    writer.dedent();
    writer << "\n}";
}

// Emit a scope's `"parameters"` array from the fields of `structTypeLayout`, which holds the
// scope's contents: one field per parameter declared in that scope. A scope's contents are always
// modeled as a `struct`, so this is required to be a `Struct` layout — possibly with zero fields,
// which correctly yields `"parameters": []`.
static void emitReflectionScopeParametersJSON(
    PrettyWriter& writer,
    slang::TypeLayoutReflection* structTypeLayout,
    ReflectionTracker& reflectionTracker)
{
    SLANG_ASSERT(structTypeLayout->getKind() == slang::TypeReflection::Kind::Struct);

    writer.maybeComma();
    writer << "\"parameters\": [\n";
    writer.indent();
    auto paramCount = structTypeLayout->getFieldCount();
    for (auto pp : makeRange(paramCount))
    {
        if (pp != 0)
            writer << ",\n";
        emitReflectionParamJSON(writer, structTypeLayout->getFieldByIndex(pp), reflectionTracker);
    }
    writer.dedent();
    writer << "\n]";
}

// Describe a program scope (the global scope, or an entry point's scope) as a JSON object,
// following the same kind-based traversal as `printScope` in `examples/reflection-api/main.cpp`.
// The key detail the flat `parameters` list cannot express is the binding of the constant buffer
// that a scope's parameters are automatically gathered into: that container occupies a register /
// descriptor slot / space of its own, reported here as the scope's `binding`.
//
// A scope layout is one of exactly two shapes, so both are handled explicitly and anything else
// asserts. `ScopeLayoutBuilder::endLayout` (`slang-parameter-binding.cpp`) builds the scope as a
// `StructTypeLayout` of its parameters, then passes it to `createConstantBufferTypeLayoutIfNeeded`,
// which either returns that struct unchanged (an unwrapped scope, `kind: "none"`) or wraps it in a
// parameter-group layout whose element var-layout is that same struct (`kind: "constantBuffer"`).
static void emitReflectionScopeJSON(
    PrettyWriter& writer,
    slang::VariableLayoutReflection* scopeVarLayout,
    ReflectionTracker& reflectionTracker)
{
    writer << "{\n";
    writer.indent();
    CommaTrackerRAII commaTracker(writer);

    auto scopeTypeLayout = scopeVarLayout->getTypeLayout();
    switch (scopeTypeLayout->getKind())
    {
    case slang::TypeReflection::Kind::Struct:
        writer.maybeComma();
        writer << "\"kind\": \"none\"";
        emitReflectionScopeParametersJSON(writer, scopeTypeLayout, reflectionTracker);
        break;

    case slang::TypeReflection::Kind::ConstantBuffer:
        writer.maybeComma();
        writer << "\"kind\": \"constantBuffer\"";

        emitReflectionVarBindingInfoJSON(writer, scopeTypeLayout->getContainerVarLayout());

        emitReflectionScopeParametersJSON(
            writer,
            scopeTypeLayout->getElementVarLayout()->getTypeLayout(),
            reflectionTracker);
        break;

    default:
        SLANG_ASSERT(!"unexpected type layout kind for a program scope");
        break;
    }

    writer.dedent();
    writer << "\n}";
}


static void emitEntryPointParamJSON(
    PrettyWriter& writer,
    slang::VariableLayoutReflection* param,
    SlangCompileRequest* request,
    int entryPointIndex)
{
    writer << "{\n";
    writer.indent();

    if (auto name = param->getName())
    {
        emitReflectionNameInfoJSON(writer, name);
    }

    emitReflectionVarBindingInfoJSON(writer, param, request, entryPointIndex);

    writer.dedent();
    writer << "\n}";
}


static void emitReflectionTypeParamJSON(
    PrettyWriter& writer,
    slang::TypeParameterReflection* typeParam,
    ReflectionTracker& reflectionTracker)
{
    writer << "{\n";
    writer.indent();
    emitReflectionNameInfoJSON(writer, typeParam->getName());
    writer << ",\n";
    writer << "\"constraints\": \n";
    writer << "[\n";
    writer.indent();
    auto constraintCount = typeParam->getConstraintCount();
    for (auto ee : makeRange(constraintCount))
    {
        if (ee != 0)
            writer << ",\n";
        emitReflectionTypeJSON(writer, typeParam->getConstraintByIndex(ee), reflectionTracker);
    }
    writer.dedent();
    writer << "\n]";
    writer.dedent();
    writer << "\n}";
}

static void emitReflectionEntryPointJSON(
    PrettyWriter& writer,
    SlangCompileRequest* request,
    slang::ShaderReflection* programReflection,
    int entryPointIndex)
{
    ReflectionTracker reflectionTracker;
    slang::EntryPointReflection* entryPoint =
        programReflection->getEntryPointByIndex(entryPointIndex);

    writer << "{\n";
    writer.indent();

    emitReflectionNameInfoJSON(writer, entryPoint->getName());

    switch (entryPoint->getStage())
    {
    case SLANG_STAGE_VERTEX:
        writer << ",\n\"stage\": \"vertex\"";
        break;
    case SLANG_STAGE_HULL:
        writer << ",\n\"stage\": \"hull\"";
        break;
    case SLANG_STAGE_DOMAIN:
        writer << ",\n\"stage\": \"domain\"";
        break;
    case SLANG_STAGE_GEOMETRY:
        writer << ",\n\"stage\": \"geometry\"";
        break;
    case SLANG_STAGE_FRAGMENT:
        writer << ",\n\"stage\": \"fragment\"";
        break;
    case SLANG_STAGE_COMPUTE:
        writer << ",\n\"stage\": \"compute\"";
        break;
    case SLANG_STAGE_MESH:
        writer << ",\n\"stage\": \"mesh\"";
        break;
    case SLANG_STAGE_AMPLIFICATION:
        writer << ",\n\"stage\": \"amplification\"";
        break;
    case SLANG_STAGE_NODE:
        writer << ",\n\"stage\": \"node\"";
        break;
    default:
        break;
    }

    writer << ",\n\"scope\": ";
    emitReflectionScopeJSON(writer, entryPoint->getVarLayout(), reflectionTracker);

    auto entryPointParameterCount = entryPoint->getParameterCount();
    if (entryPointParameterCount)
    {
        writer << ",\n\"parameters\": [\n";
        writer.indent();

        for (auto pp : makeRange(entryPointParameterCount))
        {
            if (pp != 0)
                writer << ",\n";

            auto parameter = entryPoint->getParameterByIndex(pp);
            emitReflectionParamJSON(writer, parameter, reflectionTracker);
        }

        writer.dedent();
        writer << "\n]";
    }
    if (entryPoint->usesAnySampleRateInput())
    {
        writer << ",\n\"usesAnySampleRateInput\": true";
    }
    if (auto resultVarLayout = entryPoint->getResultVarLayout())
    {
        writer << ",\n\"result\": ";
        emitReflectionParamJSON(writer, resultVarLayout, reflectionTracker);
    }

    // Every stage that takes `[numthreads]`, matching `needsNumThreads` in
    // `slang-check-shader.cpp`. A thread-launch node has no attribute and reports its implicit
    // size of 1x1x1.
    auto stage = entryPoint->getStage();
    if (stage == SLANG_STAGE_COMPUTE || stage == SLANG_STAGE_MESH ||
        stage == SLANG_STAGE_AMPLIFICATION || stage == SLANG_STAGE_NODE)
    {
        SlangUInt threadGroupSize[3];
        entryPoint->getComputeThreadGroupSize(3, threadGroupSize);

        writer << ",\n\"threadGroupSize\": [";
        for (int ii = 0; ii < 3; ++ii)
        {
            if (ii != 0)
                writer << ", ";
            writer << threadGroupSize[ii];
        }
        writer << "]";
    }

    // If code generation has been performed, print out the parameter usage by this entry point.
    if (request && (request->getCompileFlags() & SLANG_COMPILE_FLAG_NO_CODEGEN) == 0)
    {
        writer << ",\n\"bindings\": [\n";
        writer.indent();

        auto programParameterCount = programReflection->getParameterCount();
        for (auto pp : makeRange(programParameterCount))
        {
            if (pp != 0)
                writer << ",\n";

            auto parameter = programReflection->getParameterByIndex(pp);
            emitEntryPointParamJSON(writer, parameter, request, entryPointIndex);
        }

        writer.dedent();
        writer << "\n]";
    }

    emitUserAttributes(writer, entryPoint->getFunction());

    writer.dedent();
    writer << "\n}";
}

static void emitReflectionJSON(
    PrettyWriter& writer,
    SlangCompileRequest* request,
    slang::ShaderReflection* programReflection)
{
    ReflectionTracker reflectionTracker;
    writer << "{\n";
    writer.indent();

    // Absence of this field is implicitly version "1.0". Additive output changes bump the
    // minor version: the scope objects in "1.1"; the "fullName" field on type objects in
    // "1.2". One value-level change rides along with "1.2": the string naming a pointer
    // pointee that is not expanded now holds the pointee's full type name.
    writer << "\"version\": \"1.2\",\n";

    writer << "\"parameters\": [\n";
    writer.indent();

    auto parameterCount = programReflection->getParameterCount();
    for (auto pp : makeRange(parameterCount))
    {
        if (pp != 0)
            writer << ",\n";

        auto parameter = programReflection->getParameterByIndex(pp);
        emitReflectionParamJSON(writer, parameter, reflectionTracker);
    }

    writer.dedent();
    writer << "\n]";

    writer << ",\n\"globalScope\": ";
    emitReflectionScopeJSON(
        writer,
        programReflection->getGlobalParamsVarLayout(),
        reflectionTracker);

    auto entryPointCount = programReflection->getEntryPointCount();
    if (entryPointCount)
    {
        writer << ",\n\"entryPoints\": [\n";
        writer.indent();

        for (auto ee : makeRange(entryPointCount))
        {
            if (ee != 0)
                writer << ",\n";

            emitReflectionEntryPointJSON(writer, request, programReflection, (int)ee);
        }

        writer.dedent();
        writer << "\n]";
    }

    auto genParamCount = programReflection->getTypeParameterCount();
    if (genParamCount)
    {
        writer << ",\n\"typeParams\":\n";
        writer << "[\n";
        writer.indent();
        for (auto ee : makeRange(genParamCount))
        {
            if (ee != 0)
                writer << ",\n";

            auto typeParam = programReflection->getTypeParameterByIndex(ee);
            emitReflectionTypeParamJSON(writer, typeParam, reflectionTracker);
        }
        writer.dedent();
        writer << "\n]";
    }

    {
        SlangUInt count = programReflection->getHashedStringCount();
        if (count)
        {
            writer << ",\n\"hashedStrings\": {\n";
            writer.indent();

            for (SlangUInt i = 0; i < count; ++i)
            {
                if (i)
                {
                    writer << ",\n";
                }

                size_t charsCount;
                const char* chars = programReflection->getHashedString(i, &charsCount);
                const int hash = spComputeStringHash(chars, charsCount);

                writer.writeEscapedString(UnownedStringSlice(chars, charsCount));
                writer << ": ";

                writer << hash;
            }

            writer.dedent();
            writer << "\n}\n";
        }
    }

    // Emit the bindless space index
    auto bindlessSpaceIndex = programReflection->getBindlessSpaceIndex();
    if (bindlessSpaceIndex >= 0)
    {
        writer << ",\n\"bindlessSpaceIndex\": " << bindlessSpaceIndex;
    }

    writer.dedent();
    writer << "\n}\n";
}

void emitReflectionJSON(
    SlangCompileRequest* request,
    SlangReflection* reflection,
    PrettyWriter& writer)
{
    auto programReflection = (slang::ShaderReflection*)reflection;
    g_inProgramLayout = programReflection;
    emitReflectionJSON(writer, request, programReflection);
}

} // namespace Slang


extern "C"
{
    SLANG_API SlangResult spReflection_ToJson(
        SlangReflection* reflection,
        SlangCompileRequest* request,
        ISlangBlob** outBlob)
    {
        using namespace Slang;
        PrettyWriter writer;
        emitReflectionJSON(request, reflection, writer);
        *outBlob = StringBlob::moveCreate(writer.getBuilder()).detach();
        return SLANG_OK;
    }
}
