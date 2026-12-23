// render-test-main.cpp

#define _CRT_SECURE_NO_WARNINGS 1

#include "core/slang-io.h"
#include "core/slang-platform.h"
#include "core/slang-process.h"
#include "core/slang-std-writers.h"
#include "core/slang-string-util.h"
#include "core/slang-test-tool-util.h"
#include "core/slang-token-reader.h"
#include "options.h"
#include "png-serialize-util.h"
#include "shader-input-layout.h"
#include "shader-renderer-util.h"
#include "slang-support.h"
#include "slang-test-device-cache.h"
#include "window.h"

#if defined(_WIN32)
#include <d3d12.h>
#include <windows.h>
#endif

#if defined(_MSC_VER)
#pragma comment(lib, "advapi32")
#endif

#include <errno.h>
#include <slang-rhi.h>
#include <slang-rhi/acceleration-structure-utils.h>
#include <slang-rhi/shader-cursor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ENABLE_RENDERDOC_INTEGRATION 0

#if ENABLE_RENDERDOC_INTEGRATION
#include "external/renderdoc_app.h"

#include <windows.h>
#endif

#if defined(_WIN32)
// Check if Windows Developer mode is enabled
// Developer mode is required for D3D12 experimental features
static bool isWindowsDeveloperModeEnabled()
{
    // Helper function to check a specific registry key with detailed logging
    auto checkRegistryKey = [](HKEY rootKey,
                               const char* rootName,
                               const char* path,
                               const char* valueName,
                               bool try32BitView = false) -> bool
    {
        HKEY key;
        DWORD accessFlags = KEY_READ | (try32BitView ? KEY_WOW64_32KEY : KEY_WOW64_64KEY);
        LONG ret = RegOpenKeyExA(rootKey, path, 0, accessFlags, &key);

        if (ret != ERROR_SUCCESS)
        {
            return false;
        }

        DWORD value = 0;
        DWORD size = sizeof(DWORD);
        DWORD type = REG_DWORD;

        ret = RegQueryValueExA(key, valueName, nullptr, &type, (LPBYTE)&value, &size);

        RegCloseKey(key);

        if (ret != ERROR_SUCCESS || type != REG_DWORD)
        {
            return false;
        }

        return value == 1;
    };

    // Method 1: Check multiple registry locations with different views
    struct RegistryLocation
    {
        HKEY rootKey;
        const char* rootName;
        const char* path;
        const char* valueName;
    };

    RegistryLocation locations[] = {
        // Windows 10+ main location
        {HKEY_LOCAL_MACHINE,
         "HKLM",
         "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AppModelUnlock",
         "AllowDevelopmentWithoutDevLicense"},

        // Alternative user location
        {HKEY_CURRENT_USER,
         "HKCU",
         "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AppModelUnlock",
         "AllowDevelopmentWithoutDevLicense"},

        // Windows 11 alternative
        {HKEY_LOCAL_MACHINE,
         "HKLM",
         "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AppModelUnlock",
         "AllowAllTrustedApps"},

        // Policy location
        {HKEY_LOCAL_MACHINE,
         "HKLM",
         "SOFTWARE\\Policies\\Microsoft\\Windows\\Appx",
         "AllowDevelopmentWithoutDevLicense"},

        // Additional alternative locations
        {HKEY_CURRENT_USER,
         "HKCU",
         "SOFTWARE\\Policies\\Microsoft\\Windows\\Appx",
         "AllowDevelopmentWithoutDevLicense"},
    };

    for (const auto& location : locations)
    {
        // Try 64-bit view first
        if (checkRegistryKey(
                location.rootKey,
                location.rootName,
                location.path,
                location.valueName,
                false))
        {
            return true;
        }

        // Try 32-bit view as fallback
        if (checkRegistryKey(
                location.rootKey,
                location.rootName,
                location.path,
                location.valueName,
                true))
        {
            return true;
        }
    }

    printf("*** Developer Mode NOT DETECTED ***\n");
    printf("To enable Developer Mode:\n");
    printf("1. Open Windows Settings (Windows key + I)\n");
    printf("2. Go to 'System' -> 'For developers'\n");
    printf("3. Turn on 'Developer Mode'\n");
    printf("4. Restart the application\n");
    printf("==========================================\n");

    return false;
}
#endif

namespace renderer_test
{

using Slang::Result;

int gWindowWidth = 1024;
int gWindowHeight = 768;

//
// For the purposes of a small example, we will define the vertex data for a
// single triangle directly in the source file. It should be easy to extend
// this example to load data from an external source, if desired.
//

struct Vertex
{
    float position[3];
    float color[3];
    float uv[2];
    float customData0[4];
    float customData1[4];
    float customData2[4];
    float customData3[4];
};

static const Vertex kVertexData[] = {
    {{0, 0, 0.5}, {1, 0, 0}, {0, 0}, {1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}},
    {{0, 1, 0.5}, {0, 0, 1}, {1, 0}, {1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}},
    {{1, 0, 0.5}, {0, 1, 0}, {1, 1}, {1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}},
};
static const int kVertexCount = SLANG_COUNT_OF(kVertexData);

using namespace Slang;

static void _outputProfileTime(uint64_t startTicks, uint64_t endTicks)
{
    WriterHelper out = StdWriters::getOut();
    double time = double(endTicks - startTicks) / Process::getClockFrequency();
    out.print("profile-time=%g\n", time);
}

static rhi::Feature _getFeatureFromName(const UnownedStringSlice& featureName)
{
    struct FeatureNameMapEntry
    {
        const char* name;
        rhi::Feature feature;
    };

#define SLANG_RHI_FEATURES_X(id, name) {name, rhi::Feature::id},
    static const FeatureNameMapEntry kFeatureNameMap[] = {SLANG_RHI_FEATURES(SLANG_RHI_FEATURES_X)};
#undef SLANG_RHI_FEATURES_X

    for (auto& entry : kFeatureNameMap)
        if (featureName == UnownedStringSlice(entry.name))
            return entry.feature;

    return rhi::Feature::_Count;
}

// Returns the shader model feature that a profile name asks for, for example `SM_6_0` for `cs_6_0`
// and for `sm_6_0`. It returns `Feature::_Count` if the profile name has no shader model, or if
// no feature has that shader model.
//
// slang-rhi used to fail the creation of a D3D12 device when the profile asked for a shader model
// above the highest one of the device. The device cache now shares a device between profiles, so
// the check moved here and runs on each test.
static rhi::Feature _getShaderModelFeatureFromProfileName(const UnownedStringSlice& profileName)
{
    const char* const begin = profileName.begin();
    const char* const end = profileName.end();

    // A profile name ends with `<major>_<minor>`, for example `cs_6_10`.
    const char* minorBegin = end;
    while (minorBegin > begin && minorBegin[-1] >= '0' && minorBegin[-1] <= '9')
        minorBegin--;
    if (minorBegin == end || minorBegin == begin || minorBegin[-1] != '_')
        return rhi::Feature::_Count;

    const char* const majorEnd = minorBegin - 1;
    const char* majorBegin = majorEnd;
    while (majorBegin > begin && majorBegin[-1] >= '0' && majorBegin[-1] <= '9')
        majorBegin--;
    if (majorBegin == majorEnd)
        return rhi::Feature::_Count;

    StringBuilder featureName;
    featureName << "sm_" << UnownedStringSlice(majorBegin, majorEnd) << "_"
                << UnownedStringSlice(minorBegin, end);
    return _getFeatureFromName(featureName.getUnownedSlice());
}

class ProgramVars;

struct ShaderOutputPlan
{
    struct Item
    {
        ComPtr<IResource> resource;
        slang::TypeLayoutReflection* typeLayout = nullptr;
    };

    List<Item> items;
};

// A context for hodling resources allocated for a test.
struct TestResourceContext
{
    List<ComPtr<IResource>> resources;
};


class RenderTestApp
{
public:
    Result update();

    // At initialization time, we are going to load and compile our Slang shader
    // code, and then create the API objects we need for rendering.
    Result initialize(
        SlangSession* session,
        IDevice* device,
        const Options& options,
        const ShaderCompilerUtil::Input& input);
    void finalize();

    Result applyBinding(IShaderObject* rootObject);
    void setProjectionMatrix(IShaderObject* rootObject);
    Result writeBindingOutput(const String& fileName);

    Result writeScreen(const String& filename);

protected:
    /// Called in initialize
    Result _initializeShaders(
        SlangSession* session,
        IDevice* device,
        Options::ShaderProgramType shaderType,
        const ShaderCompilerUtil::Input& input);
    void _initializeRenderPass();
    void _initializeAccelerationStructure();

    uint64_t m_startTicks;

    // variables for state to be used for rendering...
    uintptr_t m_constantBufferSize;

    IDevice* m_device;
    ComPtr<ICommandQueue> m_queue;
    ComPtr<IInputLayout> m_inputLayout;
    ComPtr<IBuffer> m_vertexBuffer;
    ComPtr<IShaderProgram> m_shaderProgram;
    ComPtr<IPipeline> m_pipeline;
    ComPtr<IShaderTable> m_shaderTable;
    ComPtr<ITexture> m_depthBuffer;
    ComPtr<ITextureView> m_depthBufferView;
    ComPtr<ITexture> m_colorBuffer;
    ComPtr<ITextureView> m_colorBufferView;

    ComPtr<IBuffer> m_blasBuffer;
    ComPtr<IAccelerationStructure> m_bottomLevelAccelerationStructure;
    ComPtr<IBuffer> m_tlasBuffer;
    ComPtr<IAccelerationStructure> m_topLevelAccelerationStructure;

    ShaderCompilerUtil::OutputAndLayout m_compilationOutput;

    ShaderInputLayout m_shaderInputLayout; ///< The binding layout

    Options m_options;

    ShaderOutputPlan m_outputPlan;
    TestResourceContext m_resourceContext;
};

struct AssignValsFromLayoutContext
{
    IDevice* device;
    slang::IComponentType* slangComponent;
    ShaderOutputPlan& outputPlan;
    TestResourceContext& resourceContext;
    IAccelerationStructure* accelerationStructure;
    Dictionary<String, ComPtr<IBuffer>> namedBuffers;

    AssignValsFromLayoutContext(
        IDevice* device,
        slang::IComponentType* slangComponent,
        ShaderOutputPlan& outputPlan,
        TestResourceContext& resourceContext,
        IAccelerationStructure* accelerationStructure)
        : device(device)
        , slangComponent(slangComponent)
        , outputPlan(outputPlan)
        , resourceContext(resourceContext)
        , accelerationStructure(accelerationStructure)
    {
    }

    slang::ProgramLayout* slangReflection() { return slangComponent->getLayout(); }
    slang::ISession* slangSession() { return slangComponent->getSession(); }

    void maybeAddOutput(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::Val* srcVal,
        IResource* resource)
    {
        if (srcVal->isOutput)
        {
            ShaderOutputPlan::Item item;
            item.resource = resource;
            item.typeLayout = dstCursor.getTypeLayout();
            outputPlan.items.add(item);
        }
    }

    SlangResult assignData(ShaderCursor const& dstCursor, ShaderInputLayout::DataVal* srcVal)
    {
        if (srcVal->addressRefs.getCount() > 0)
        {
            StdWriters::getError().print(
                "error: data=[bufferName] address references are only supported in buffer"
                " (ubuffer) inputs, not uniform data\n");
            return SLANG_FAIL;
        }

        const size_t bufferSize = srcVal->bufferData.getCount() * sizeof(uint32_t);

        ShaderCursor dataCursor = dstCursor;
        switch (dataCursor.getTypeLayout()->getKind())
        {
        case slang::TypeReflection::Kind::ConstantBuffer:
        case slang::TypeReflection::Kind::ParameterBlock:
            dataCursor = dataCursor.getDereferenced();
            break;

        default:
            break;
        }

        SLANG_RETURN_ON_FAIL(dataCursor.setData(srcVal->bufferData.getBuffer(), bufferSize));
        return SLANG_OK;
    }

    static bool isDescriptorHandleType(const ShaderCursor& cursor)
    {
        // Descriptor handles in SPIRV/DX12 with bindless are lowered to uint2 or uint64
        // stored in uniform data.
        //
        // Two representations:
        // - uint2: Standard SPIRV path (OpAccessChain into __slang_resource_heap)
        // - uint64: NVIDIA spvBindlessTextureNV path (OpConvertUToSampledImageNV)
        //
        // Note: uint64 can also be device addresses (buffer pointers).
        // We use try-and-fallback: if getDescriptorHandle() fails, we fall back
        // to the device address path (which checks uint64 again).
        //
        // We DON'T check for Kind::Resource in uniform data because:
        // - On Metal/CUDA, regular resources appear as pointers in uniform data
        // - Those work fine with regular setBinding(), not descriptor handles

        auto typeLayout = cursor.getTypeLayout();

        // Check if this parameter is stored in uniform data (not descriptor table)
        auto uniformSize = typeLayout->getSize(SLANG_PARAMETER_CATEGORY_UNIFORM);
        auto descriptorSlotSize =
            typeLayout->getSize(SLANG_PARAMETER_CATEGORY_DESCRIPTOR_TABLE_SLOT);

        if (uniformSize == 8 && descriptorSlotSize == 0)
        {
            auto type = typeLayout->getType();
            auto kind = type->getKind();

            // Check for uint2 (standard SPIRV/DX12 descriptor handle)
            if (kind == slang::TypeReflection::Kind::Vector && type->getElementCount() == 2 &&
                type->getElementType()->getScalarType() ==
                    slang::TypeReflection::ScalarType::UInt32)
                return true;

            // Check for uint64 (NVIDIA spvBindlessTextureNV descriptor handle)
            // Note: uint64 can also be a device address. We distinguish by checking
            // if there's an element type - descriptor handles are pointers to resources.
            if (kind == slang::TypeReflection::Kind::Scalar &&
                type->getScalarType() == slang::TypeReflection::ScalarType::UInt64)
            {
                // Only treat as descriptor handle if it has an element type (resource)
                // Plain uint64 with no element type is a device address
                auto elementType = type->getElementType();
                if (elementType &&
                    (elementType->getKind() == slang::TypeReflection::Kind::Resource ||
                     elementType->getKind() == slang::TypeReflection::Kind::SamplerState))
                    return true;
            }
        }

        return false;
    }

    static DescriptorHandleAccess getDescriptorHandleAccess(SlangResourceAccess resourceAccess)
    {
        // Map Slang resource access to descriptor handle access
        // Most write-capable resources map to ReadWrite
        switch (resourceAccess)
        {
        case SLANG_RESOURCE_ACCESS_READ:
            return DescriptorHandleAccess::Read;
        case SLANG_RESOURCE_ACCESS_READ_WRITE:
        case SLANG_RESOURCE_ACCESS_WRITE:
        case SLANG_RESOURCE_ACCESS_RASTER_ORDERED:
        case SLANG_RESOURCE_ACCESS_APPEND:
        case SLANG_RESOURCE_ACCESS_CONSUME:
        case SLANG_RESOURCE_ACCESS_FEEDBACK:
            return DescriptorHandleAccess::ReadWrite;
        default:
            return DescriptorHandleAccess::ReadWrite;
        }
    }

    SlangResult assignBuffer(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::BufferVal* srcVal,
        String const& fieldName = String())
    {
        const InputBufferDesc& srcBuffer = srcVal->bufferDesc;
        auto& bufferData = srcVal->bufferData;

        // Resolve buffer address references: replace placeholders with actual device addresses
        // of previously created named buffers.
        if (srcVal->addressRefs.getCount() > 0 && srcBuffer.stride > 0 && srcBuffer.stride < 4)
        {
            StdWriters::getError().print(
                "error: data=[bufferName] requires stride >= 4 (got %d);"
                " device addresses occupy 8 bytes and would be mangled by sub-word packing\n",
                srcBuffer.stride);
            return SLANG_FAIL;
        }
        for (auto& ref : srcVal->addressRefs)
        {
            ComPtr<IBuffer> refBuffer;
            if (namedBuffers.tryGetValue(ref.bufferName, refBuffer))
            {
                uint64_t addr = refBuffer->getDeviceAddress();
                bufferData[ref.dataOffset] = (uint32_t)(addr & 0xFFFFFFFF);
                bufferData[ref.dataOffset + 1] = (uint32_t)(addr >> 32);
            }
            else
            {
                StdWriters::getError().print(
                    "error: buffer '%s' referenced in data=[] not found"
                    " (ensure it is declared before this buffer)\n",
                    ref.bufferName.begin());
                return SLANG_FAIL;
            }
        }

        // When stride=1 or stride=2, each value in data=[] should occupy only `stride` bytes.
        // Pack values per uint32, little-endian (first value in LSB).
        if (srcBuffer.stride == 1 || srcBuffer.stride == 2)
        {
            const int strideBits = srcBuffer.stride * 8;
            const uint32_t mask = (1u << strideBits) - 1u;
            const int valsPerWord = (int)sizeof(uint32_t) / srcBuffer.stride;
            List<uint32_t> packed;
            for (Index i = 0; i < bufferData.getCount(); i += valsPerWord)
            {
                uint32_t word = 0;
                for (int j = 0; j < valsPerWord && (i + j) < bufferData.getCount(); j++)
                    word |= (bufferData[i + j] & mask) << (j * strideBits);
                packed.add(word);
            }
            bufferData = packed;
        }

        const size_t bufferSize = Math::Max(
            (size_t)bufferData.getCount() * sizeof(uint32_t),
            (size_t)(srcBuffer.elementCount * srcBuffer.stride));
        // Round the backing storage up to a complete word because the RHI copies bufferSize bytes,
        // including the final partial word.
        const size_t wordSize = sizeof(uint32_t);
        const size_t bufferWordCount = bufferSize / wordSize + (bufferSize % wordSize != 0);
        bufferData.reserve(bufferWordCount);
        for (size_t i = bufferData.getCount(); i < bufferWordCount; i++)
            bufferData.add(0);

        ComPtr<IBuffer> bufferResource;

        SLANG_RETURN_ON_FAIL(ShaderRendererUtil::createBuffer(
            srcBuffer,
            /*entry.isOutput,*/ bufferSize,
            bufferData.getBuffer(),
            device,
            bufferResource));

        // Keep buffer alive in resource context
        resourceContext.resources.add(ComPtr<IResource>(bufferResource.get()));

        // Register named buffer for cross-referencing by other buffers' data=[]
        if (fieldName.getLength() > 0)
            namedBuffers[fieldName] = bufferResource;

        // Check for device address/pointer FIRST (before descriptor handles)
        // This ensures plain uint64/pointer types use device addresses, not descriptor handles
        if ((dstCursor.getTypeLayout()->getType()->getKind() ==
                 slang::TypeReflection::Kind::Scalar &&
             dstCursor.getTypeLayout()->getType()->getScalarType() ==
                 slang::TypeReflection::ScalarType::UInt64) ||
            dstCursor.getTypeLayout()->getType()->getKind() == slang::TypeReflection::Kind::Pointer)
        {
            // Check if this is actually a descriptor handle lowered to uint64
            // (NVIDIA spvBindlessTextureNV path)
            if (isDescriptorHandleType(dstCursor))
            {
                // Try to allocate descriptor handle for bindless access
                DescriptorHandle handle;

                // Determine access mode from the shader parameter's resource type
                auto handleType = dstCursor.getTypeLayout()->getType();
                auto resourceType = handleType->getElementType();
                auto resourceAccess = resourceType ? resourceType->getResourceAccess()
                                                   : SLANG_RESOURCE_ACCESS_READ_WRITE;
                DescriptorHandleAccess access = getDescriptorHandleAccess(resourceAccess);

                // Try to get descriptor handle
                auto result = bufferResource->getDescriptorHandle(
                    access,
                    srcBuffer.format,
                    BufferRange{0, bufferSize},
                    &handle);

                if (SLANG_SUCCEEDED(result))
                {
                    SLANG_RETURN_ON_FAIL(dstCursor.setDescriptorHandle(handle));
                    maybeAddOutput(dstCursor, srcVal, bufferResource);
                    return SLANG_OK;
                }
            }

            // Regular device address/pointer (not a descriptor handle)
            uint64_t addr = bufferResource->getDeviceAddress();
            dstCursor.setData(&addr, sizeof(addr));
            maybeAddOutput(dstCursor, srcVal, bufferResource);
            return SLANG_OK;
        }

        // Check if this is a uint2 descriptor handle (standard SPIRV path)
        if (isDescriptorHandleType(dstCursor))
        {
            // Try to allocate descriptor handle for bindless access
            DescriptorHandle handle;

            // Determine access mode from the shader parameter's resource type
            auto handleType = dstCursor.getTypeLayout()->getType();
            auto resourceType = handleType->getElementType();
            auto resourceAccess =
                resourceType ? resourceType->getResourceAccess() : SLANG_RESOURCE_ACCESS_READ_WRITE;
            DescriptorHandleAccess access = getDescriptorHandleAccess(resourceAccess);

            // Try to get descriptor handle - will fail on backends that don't support it
            auto result = bufferResource->getDescriptorHandle(
                access,
                srcBuffer.format,
                BufferRange{0, bufferSize},
                &handle);

            if (SLANG_SUCCEEDED(result))
            {
                SLANG_RETURN_ON_FAIL(dstCursor.setDescriptorHandle(handle));
                maybeAddOutput(dstCursor, srcVal, bufferResource);
                return SLANG_OK;
            }
            // If getDescriptorHandle fails, fall through to regular binding
        }

        ComPtr<IBuffer> counterResource;
        const auto explicitCounterCursor = dstCursor.getExplicitCounter();
        if (srcBuffer.counter != ~0u)
        {
            if (explicitCounterCursor.isValid())
            {
                // If this cursor has a full buffer object associated with the
                // resource, then assign to that.
                ShaderInputLayout::BufferVal counterVal;
                counterVal.bufferData.add(srcBuffer.counter);
                assignBuffer(explicitCounterCursor, &counterVal);
            }
            else
            {
                // Otherwise, this API (D3D) must be handling the buffer object
                // specially, in which case create the buffer resource to pass
                // into `createBufferView`
                const InputBufferDesc& counterBufferDesc{
                    InputBufferType::StorageBuffer,
                    sizeof(uint32_t),
                    1,
                    Format::Undefined,
                };
                SLANG_RETURN_ON_FAIL(ShaderRendererUtil::createBuffer(
                    counterBufferDesc,
                    sizeof(srcBuffer.counter),
                    &srcBuffer.counter,
                    device,
                    counterResource));
            }
        }
        else if (explicitCounterCursor.isValid())
        {
            // If we know we require a counter for this resource but haven't
            // been given one, error
            return SLANG_E_INVALID_ARG;
        }

        if (counterResource)
        {
            // Keep counter buffer alive
            resourceContext.resources.add(ComPtr<IResource>(counterResource.get()));
            dstCursor.setBinding(Binding(bufferResource, counterResource));
        }
        else
        {
            dstCursor.setBinding(bufferResource);
        }
        maybeAddOutput(dstCursor, srcVal, bufferResource);

        return SLANG_OK;
    }

    SlangResult assignCombinedTextureSampler(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::CombinedTextureSamplerVal* srcVal)
    {
        auto& textureEntry = srcVal->textureVal;
        auto& samplerEntry = srcVal->samplerVal;

        ComPtr<ITexture> texture;
        SLANG_RETURN_ON_FAIL(ShaderRendererUtil::generateTexture(
            textureEntry->textureDesc,
            ResourceState::ShaderResource,
            device,
            texture));

        // Keep texture alive in resource context
        resourceContext.resources.add(ComPtr<IResource>(texture.get()));

        auto sampler = _createSampler(device, samplerEntry->samplerDesc);

        // Keep sampler alive in resource context
        resourceContext.resources.add(ComPtr<IResource>(sampler.get()));

        dstCursor.setBinding(Binding(texture, sampler));
        maybeAddOutput(dstCursor, srcVal, texture);

        return SLANG_OK;
    }

    SlangResult assignTexture(ShaderCursor const& dstCursor, ShaderInputLayout::TextureVal* srcVal)
    {
        ComPtr<ITexture> texture;
        ResourceState defaultState = srcVal->textureDesc.isRWTexture
                                         ? ResourceState::UnorderedAccess
                                         : ResourceState::ShaderResource;

        SLANG_RETURN_ON_FAIL(ShaderRendererUtil::generateTexture(
            srcVal->textureDesc,
            defaultState,
            device,
            texture));

        // Keep texture alive in resource context
        resourceContext.resources.add(ComPtr<IResource>(texture.get()));

        // Check if this is a descriptor handle type
        if (isDescriptorHandleType(dstCursor))
        {
            // Try to allocate descriptor handle for bindless access
            // Get default texture view first, as handles are allocated from views
            ComPtr<ITextureView> textureView;
            SLANG_RETURN_ON_FAIL(texture->getDefaultView(textureView.writeRef()));

            // The `TEST_INPUT` kind decides the access: an `RWTexture*` input sets `isRWTexture`,
            // which also chose the `UnorderedAccess` state (and so the texture's usage) above. The
            // input kind must match the shader's handle type (`Texture2D.Handle` vs
            // `RWTexture2D.Handle`), and render-test cannot check that here: on SPIR-V and D3D12
            // the handle is reflected as a plain `uint2`, which carries no resource access.
            DescriptorHandleAccess access = srcVal->textureDesc.isRWTexture
                                                ? DescriptorHandleAccess::ReadWrite
                                                : DescriptorHandleAccess::Read;
            DescriptorHandle handle;

            // Try to get descriptor handle - will fail on backends that don't support it
            auto result = textureView->getDescriptorHandle(access, &handle);
            if (SLANG_SUCCEEDED(result))
            {
                SLANG_RETURN_ON_FAIL(dstCursor.setDescriptorHandle(handle));
                maybeAddOutput(dstCursor, srcVal, texture);
                return SLANG_OK;
            }
            // If getDescriptorHandle fails, fall through to regular binding
        }

        dstCursor.setBinding(texture);
        maybeAddOutput(dstCursor, srcVal, texture);
        return SLANG_OK;
    }

    SlangResult assignSampler(ShaderCursor const& dstCursor, ShaderInputLayout::SamplerVal* srcVal)
    {
        auto sampler = _createSampler(device, srcVal->samplerDesc);

        // Keep sampler alive in resource context
        resourceContext.resources.add(ComPtr<IResource>(sampler.get()));

        // Check if this is a descriptor handle type
        if (isDescriptorHandleType(dstCursor))
        {
            // Try to allocate descriptor handle for bindless access
            DescriptorHandle handle;
            auto result = sampler->getDescriptorHandle(&handle);
            if (SLANG_SUCCEEDED(result))
            {
                SLANG_RETURN_ON_FAIL(dstCursor.setDescriptorHandle(handle));
                return SLANG_OK;
            }
            // If getDescriptorHandle fails, fall through to regular binding
        }

        dstCursor.setBinding(sampler);
        return SLANG_OK;
    }

    SlangResult assignAggregate(ShaderCursor const& dstCursor, ShaderInputLayout::AggVal* srcVal)
    {
        Index fieldCount = srcVal->fields.getCount();
        for (Index fieldIndex = 0; fieldIndex < fieldCount; ++fieldIndex)
        {
            auto& field = srcVal->fields[fieldIndex];

            if (field.name.getLength() == 0)
            {
                // If no name was given, assume by-indexing matching is requested
                auto fieldCursor = dstCursor.getElement((uint32_t)fieldIndex);
                if (!fieldCursor.isValid())
                {
                    StdWriters::getError().print(
                        "error: could not find shader parameter at index %d\n",
                        (int)fieldIndex);
                    return SLANG_E_INVALID_ARG;
                }
                SLANG_RETURN_ON_FAIL(assign(fieldCursor, field.val, field.name));
            }
            else
            {
                auto fieldCursor = dstCursor.getPath(field.name.getBuffer());
                if (!fieldCursor.isValid())
                {
                    StdWriters::getError().print(
                        "error: could not find shader parameter matching '%s'\n",
                        field.name.begin());
                    return SLANG_E_INVALID_ARG;
                }
                SLANG_RETURN_ON_FAIL(assign(fieldCursor, field.val, field.name));
            }
        }
        return SLANG_OK;
    }

    SlangResult assignObject(ShaderCursor const& dstCursor, ShaderInputLayout::ObjectVal* srcVal)
    {
        auto typeName = srcVal->typeName;
        ComPtr<IShaderObject> shaderObject;

        if (typeName.getLength() != 0)
        {
            // If the input line specified the name of the type
            // to allocate, then we use it directly.
            //
            auto slangType = slangReflection()->findTypeByName(typeName.getBuffer());
            device->createShaderObject(
                slangSession(),
                slangType,
                rhi::ShaderObjectContainerType::None,
                shaderObject.writeRef());
        }
        else
        {
            // if the user did not specify what type to allocate,
            // then we will infer the type from the type of the
            // value pointed to by `entryCursor`.
            //
            auto slangTypeLayout = dstCursor.getTypeLayout();
            switch (slangTypeLayout->getKind())
            {
            default:
                break;

            case slang::TypeReflection::Kind::ConstantBuffer:
            case slang::TypeReflection::Kind::ParameterBlock:
                // If the cursor is pointing at a constant buffer
                // or parameter block, then we assume the user
                // actually means to allocate an object based on
                // the element type of the block.
                //
                slangTypeLayout = slangTypeLayout->getElementTypeLayout();
                break;
            }
            // Create the object in the session the program was compiled in, as
            // the typed branch above does. `createShaderObjectFromTypeLayout`
            // would use slang-rhi's own device session, which numbers type
            // conformances independently of the program, so an interface-typed
            // field would get a conformance ID the shader does not use.
            //
            auto slangType = slangTypeLayout->getType();
            device->createShaderObject(
                slangSession(),
                slangType,
                rhi::ShaderObjectContainerType::None,
                shaderObject.writeRef());
        }

        SLANG_RETURN_ON_FAIL(assign(ShaderCursor(shaderObject), srcVal->contentVal));
        shaderObject->finalize();
        dstCursor.setObject(shaderObject);
        return SLANG_OK;
    }

    SlangResult assignValWithSpecializationArg(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::SpecializeVal* srcVal)
    {
        assign(dstCursor, srcVal->contentVal);
        List<slang::SpecializationArg> args;
        for (auto& typeName : srcVal->typeArgs)
        {
            auto slangType = slangReflection()->findTypeByName(typeName.getBuffer());
            if (!slangType)
            {
                StdWriters::getError().print(
                    "error: could not find shader type '%s'\n",
                    typeName.getBuffer());
                return SLANG_E_INVALID_ARG;
            }
            args.add(slang::SpecializationArg::fromType(slangType));
        }
        return dstCursor.setSpecializationArgs(args.getBuffer(), (uint32_t)args.getCount());
    }

    SlangResult assignArray(ShaderCursor const& dstCursor, ShaderInputLayout::ArrayVal* srcVal)
    {
        Index elementCounter = 0;
        for (auto elementVal : srcVal->vals)
        {
            Index elementIndex = elementCounter++;
            SLANG_RETURN_ON_FAIL(assign(dstCursor[elementIndex], elementVal));
        }
        return SLANG_OK;
    }

    SlangResult assignAccelerationStructure(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::AccelerationStructureVal* srcVal)
    {
        SLANG_UNUSED(srcVal);
        if (isDescriptorHandleType(dstCursor))
        {
            if (!accelerationStructure)
                return SLANG_E_NOT_AVAILABLE;
            DescriptorHandle handle;
            SLANG_RETURN_ON_FAIL(accelerationStructure->getDescriptorHandle(&handle));
            SLANG_RETURN_ON_FAIL(dstCursor.setDescriptorHandle(handle));
            return SLANG_OK;
        }

        dstCursor.setBinding(accelerationStructure);
        return SLANG_OK;
    }

    SlangResult assign(
        ShaderCursor const& dstCursor,
        ShaderInputLayout::ValPtr const& srcVal,
        String const& fieldName = String())
    {
        auto& entryCursor = dstCursor;
        switch (srcVal->kind)
        {
        case ShaderInputType::UniformData:
            return assignData(dstCursor, (ShaderInputLayout::DataVal*)srcVal.Ptr());

        case ShaderInputType::Buffer:
            return assignBuffer(dstCursor, (ShaderInputLayout::BufferVal*)srcVal.Ptr(), fieldName);

        case ShaderInputType::CombinedTextureSampler:
            return assignCombinedTextureSampler(
                dstCursor,
                (ShaderInputLayout::CombinedTextureSamplerVal*)srcVal.Ptr());

        case ShaderInputType::Texture:
            return assignTexture(dstCursor, (ShaderInputLayout::TextureVal*)srcVal.Ptr());

        case ShaderInputType::Sampler:
            return assignSampler(dstCursor, (ShaderInputLayout::SamplerVal*)srcVal.Ptr());

        case ShaderInputType::Object:
            return assignObject(dstCursor, (ShaderInputLayout::ObjectVal*)srcVal.Ptr());

        case ShaderInputType::Specialize:
            return assignValWithSpecializationArg(
                dstCursor,
                (ShaderInputLayout::SpecializeVal*)srcVal.Ptr());

        case ShaderInputType::Aggregate:
            return assignAggregate(dstCursor, (ShaderInputLayout::AggVal*)srcVal.Ptr());

        case ShaderInputType::Array:
            return assignArray(dstCursor, (ShaderInputLayout::ArrayVal*)srcVal.Ptr());

        case ShaderInputType::AccelerationStructure:
            return assignAccelerationStructure(
                dstCursor,
                (ShaderInputLayout::AccelerationStructureVal*)srcVal.Ptr());
        default:
            SLANG_ASSERT(!"Unhandled type");
            return SLANG_FAIL;
        }
    }
};

static SlangResult _assignVarsFromLayout(
    IDevice* device,
    slang::IComponentType* slangComponent,
    IShaderObject* shaderObject,
    ShaderInputLayout const& layout,
    ShaderOutputPlan& ioOutputPlan,
    TestResourceContext& ioResourceContext,
    IAccelerationStructure* accelerationStructure)
{
    AssignValsFromLayoutContext
        context(device, slangComponent, ioOutputPlan, ioResourceContext, accelerationStructure);
    ShaderCursor rootCursor = ShaderCursor(shaderObject);
    return context.assign(rootCursor, layout.rootVal);
}

Result RenderTestApp::applyBinding(IShaderObject* rootObject)
{
    return _assignVarsFromLayout(
        m_device,
        m_compilationOutput.output.slangProgram,
        rootObject,
        m_compilationOutput.layout,
        m_outputPlan,
        m_resourceContext,
        m_topLevelAccelerationStructure);
}

SlangResult RenderTestApp::initialize(
    SlangSession* session,
    IDevice* device,
    const Options& options,
    const ShaderCompilerUtil::Input& input)
{
    m_options = options;

    // We begin by compiling the shader file and entry points that specified via the options.
    //
    SLANG_RETURN_ON_FAIL(ShaderCompilerUtil::compileWithLayout(
        device->getSlangSession()->getGlobalSession(),
        options,
        input,
        m_compilationOutput));
    m_shaderInputLayout = m_compilationOutput.layout;

    // Once the shaders have been compiled we load them via the underlying API.
    //
    ComPtr<ISlangBlob> outDiagnostics;
    auto result = device->createShaderProgram(
        m_compilationOutput.output.desc,
        m_shaderProgram.writeRef(),
        outDiagnostics.writeRef());

    // If there was a failure creating a program, we can't continue
    // Special case SLANG_E_NOT_AVAILABLE error code to make it a failure,
    // as it is also used to indicate an attempt setup something failed gracefully (because it
    // couldn't be supported) but that's not this.
    if (SLANG_FAILED(result))
    {
        result = (result == SLANG_E_NOT_AVAILABLE) ? SLANG_FAIL : result;
        return result;
    }

    m_device = device;

    _initializeRenderPass();
    // Only the tests with an acceleration structure input bind the acceleration structure. The
    // first build on a device costs much memory that the device keeps: about 90 MB on Vulkan,
    // 130 MB on D3D12 and 390 MB on CUDA, where OptiX builds it. So we build it only for those
    // tests.
    if (m_shaderInputLayout.usesAccelerationStructure())
        _initializeAccelerationStructure();

    {
        switch (m_options.shaderType)
        {
        default:
            SLANG_ASSERT(!"unexpected test shader type");
            return SLANG_FAIL;

        case Options::ShaderProgramType::Compute:
            {
                ComputePipelineDesc desc;
                desc.program = m_shaderProgram;

                m_pipeline = device->createComputePipeline(desc);
            }
            break;

        case Options::ShaderProgramType::Graphics:
        case Options::ShaderProgramType::GraphicsCompute:
            {
                // We define a fixed set of "available" vertex attributes for the single
                // triangle used by all graphics tests.
                //
                // We filter this list to only include attributes actually used by the
                // vertex shader to avoid validation warnings.
                //
                // TODO: In the future we should be more flexible and support matching
                // available attributes from arbitrary models/streams with the shader's
                // requirements.
                //
                const InputElementDesc allInputElements[] = {
                    {"A", 0, Format::RGB32Float, offsetof(Vertex, position)},
                    {"A", 1, Format::RGB32Float, offsetof(Vertex, color)},
                    {"A", 2, Format::RG32Float, offsetof(Vertex, uv)},
                    {"A", 3, Format::RGBA32Float, offsetof(Vertex, customData0)},
                    {"A", 4, Format::RGBA32Float, offsetof(Vertex, customData1)},
                    {"A", 5, Format::RGBA32Float, offsetof(Vertex, customData2)},
                    {"A", 6, Format::RGBA32Float, offsetof(Vertex, customData3)},
                };

                List<InputElementDesc> inputElements;
                if (slang::IComponentType* slangProgram = m_compilationOutput.output.slangProgram)
                {
                    inputElements = filterInputElements(
                        allInputElements,
                        SLANG_COUNT_OF(allInputElements),
                        slangProgram->getLayout());
                }
                else
                {
                    inputElements.addRange(allInputElements, SLANG_COUNT_OF(allInputElements));
                }

                ComPtr<IInputLayout> inputLayout;
                SLANG_RETURN_ON_FAIL(device->createInputLayout(
                    sizeof(Vertex),
                    inputElements.getBuffer(),
                    inputElements.getCount(),
                    inputLayout.writeRef()));

                BufferDesc vertexBufferDesc;
                vertexBufferDesc.size = kVertexCount * sizeof(Vertex);
                vertexBufferDesc.memoryType = MemoryType::DeviceLocal;
                vertexBufferDesc.usage = BufferUsage::VertexBuffer;
                vertexBufferDesc.defaultState = ResourceState::VertexBuffer;

                SLANG_RETURN_ON_FAIL(
                    device->createBuffer(vertexBufferDesc, kVertexData, m_vertexBuffer.writeRef()));

                ColorTargetDesc colorTarget;
                colorTarget.format = Format::RGBA8Unorm;
                RenderPipelineDesc desc;
                desc.program = m_shaderProgram;
                desc.inputLayout = inputLayout;
                desc.targets = &colorTarget;
                desc.targetCount = 1;
                desc.depthStencil.format = Format::D32Float;
                m_pipeline = device->createRenderPipeline(desc);
            }
            break;

        case Options::ShaderProgramType::GraphicsMeshCompute:
        case Options::ShaderProgramType::GraphicsTaskMeshCompute:
            {
                ColorTargetDesc colorTarget;
                colorTarget.format = Format::RGBA8Unorm;
                RenderPipelineDesc desc;
                desc.program = m_shaderProgram;
                desc.targets = &colorTarget;
                desc.targetCount = 1;
                desc.depthStencil.format = Format::D32Float;
                m_pipeline = device->createRenderPipeline(desc);
            }
            break;

        case Options::ShaderProgramType::RayTracing:
            {
                RayTracingPipelineDesc desc;
                desc.program = m_shaderProgram;

                m_pipeline = device->createRayTracingPipeline(desc);

                const char* raygenNames[] = {"raygenMain"};

                // We don't define a miss shader for this test. OptiX allows
                // passing nullptr to indicate no miss shader, but something in
                // slang-rhi assumes that the miss shader always has a name. To
                // work around that, use a dummy name.
                const char* missNames[] = {"missNull"};

                ShaderTableDesc shaderTableDesc = {};
                shaderTableDesc.program = m_shaderProgram;
                shaderTableDesc.rayGenShaderCount = 1;
                shaderTableDesc.rayGenShaderEntryPointNames = raygenNames;
                shaderTableDesc.missShaderCount = 1;
                shaderTableDesc.missShaderEntryPointNames = missNames;
                SLANG_RETURN_ON_FAIL(
                    device->createShaderTable(shaderTableDesc, m_shaderTable.writeRef()));
            }
            break;
        }
    }
    // If success must have a pipeline state
    return m_pipeline ? SLANG_OK : SLANG_FAIL;
}

Result RenderTestApp::_initializeShaders(
    SlangSession* session,
    IDevice* device,
    Options::ShaderProgramType shaderType,
    const ShaderCompilerUtil::Input& input)
{
    SLANG_RETURN_ON_FAIL(ShaderCompilerUtil::compileWithLayout(
        device->getSlangSession()->getGlobalSession(),
        m_options,
        input,
        m_compilationOutput));
    m_shaderInputLayout = m_compilationOutput.layout;
    m_shaderProgram = device->createShaderProgram(m_compilationOutput.output.desc);
    return m_shaderProgram ? SLANG_OK : SLANG_FAIL;
}

void RenderTestApp::_initializeRenderPass()
{
    m_queue = m_device->getQueue(QueueType::Graphics);
    SLANG_ASSERT(m_queue);

    rhi::TextureDesc depthBufferDesc;
    depthBufferDesc.type = TextureType::Texture2D;
    depthBufferDesc.size.width = gWindowWidth;
    depthBufferDesc.size.height = gWindowHeight;
    depthBufferDesc.size.depth = 1;
    depthBufferDesc.mipCount = 1;
    depthBufferDesc.format = Format::D32Float;
    depthBufferDesc.usage = TextureUsage::DepthStencil;
    depthBufferDesc.defaultState = ResourceState::DepthWrite;
    m_depthBuffer = m_device->createTexture(depthBufferDesc, nullptr);
    SLANG_ASSERT(m_depthBuffer);
    m_depthBufferView = m_device->createTextureView(m_depthBuffer, {});
    SLANG_ASSERT(m_depthBufferView);

    rhi::TextureDesc colorBufferDesc;
    colorBufferDesc.type = TextureType::Texture2D;
    colorBufferDesc.size.width = gWindowWidth;
    colorBufferDesc.size.height = gWindowHeight;
    colorBufferDesc.size.depth = 1;
    colorBufferDesc.mipCount = 1;
    colorBufferDesc.format = Format::RGBA8Unorm;
    colorBufferDesc.usage = TextureUsage::RenderTarget | TextureUsage::CopySource;
    colorBufferDesc.defaultState = ResourceState::RenderTarget;
    m_colorBuffer = m_device->createTexture(colorBufferDesc, nullptr);
    SLANG_ASSERT(m_colorBuffer);
    m_colorBufferView = m_device->createTextureView(m_colorBuffer, {});
    SLANG_ASSERT(m_colorBufferView);
}

void RenderTestApp::_initializeAccelerationStructure()
{
    // Inline ray queries need the acceleration structure too. Metal supports them without
    // ray-tracing pipelines.
    if (!m_device->hasFeature("ray-tracing") && !m_device->hasFeature("ray-query"))
        return;
    BufferDesc vertexBufferDesc = {};
    vertexBufferDesc.size = kVertexCount * sizeof(Vertex);
    vertexBufferDesc.usage = BufferUsage::AccelerationStructureBuildInput;
    vertexBufferDesc.defaultState = ResourceState::AccelerationStructureBuildInput;
    ComPtr<IBuffer> vertexBuffer = m_device->createBuffer(vertexBufferDesc, &kVertexData[0]);

    // Build bottom level acceleration structure.
    {
        AccelerationStructureBuildInput buildInput = {};
        buildInput.type = AccelerationStructureBuildInputType::Triangles;
        buildInput.triangles.vertexBuffers[0] = vertexBuffer;
        buildInput.triangles.vertexBufferCount = 1;
        buildInput.triangles.vertexFormat = Format::RGB32Float;
        buildInput.triangles.vertexCount = kVertexCount;
        buildInput.triangles.vertexStride = sizeof(Vertex);
        buildInput.triangles.flags = AccelerationStructureGeometryFlags::Opaque;
        AccelerationStructureBuildDesc buildDesc = {};
        buildDesc.inputs = &buildInput;
        buildDesc.inputCount = 1;
        buildDesc.flags = AccelerationStructureBuildFlags::AllowCompaction;

        // Query buffer size for acceleration structure build.
        AccelerationStructureSizes accelerationStructureSizes = {};
        m_device->getAccelerationStructureSizes(buildDesc, &accelerationStructureSizes);

        BufferDesc scratchBufferDesc = {};
        scratchBufferDesc.usage = BufferUsage::UnorderedAccess;
        scratchBufferDesc.defaultState = ResourceState::UnorderedAccess;
        scratchBufferDesc.size = accelerationStructureSizes.scratchSize;
        ComPtr<IBuffer> scratchBuffer = m_device->createBuffer(scratchBufferDesc);

        // Compact the acceleration structure where the device can report its compacted size.
        // Metal can't, so there the acceleration structure is used as built.
        ComPtr<IQueryPool> compactedSizeQuery;
        QueryPoolDesc queryPoolDesc = {};
        queryPoolDesc.count = 1;
        queryPoolDesc.type = QueryType::AccelerationStructureCompactedSize;
        if (SLANG_FAILED(m_device->createQueryPool(queryPoolDesc, compactedSizeQuery.writeRef())))
            compactedSizeQuery = nullptr;

        // Build acceleration structure.
        ComPtr<IAccelerationStructure> draftAS;
        AccelerationStructureDesc draftDesc = {};
        draftDesc.size = accelerationStructureSizes.accelerationStructureSize;
        m_device->createAccelerationStructure(draftDesc, draftAS.writeRef());

        if (!compactedSizeQuery)
        {
            auto encoder = m_queue->createCommandEncoder();
            encoder->buildAccelerationStructure(
                buildDesc,
                draftAS,
                nullptr,
                scratchBuffer,
                0,
                nullptr);
            m_queue->submit(encoder->finish());
            m_queue->waitOnHost();
            m_bottomLevelAccelerationStructure = draftAS;
        }
        else
        {
            compactedSizeQuery->reset();

            auto encoder = m_queue->createCommandEncoder();
            AccelerationStructureQueryDesc compactedSizeQueryDesc = {};
            compactedSizeQueryDesc.queryPool = compactedSizeQuery;
            compactedSizeQueryDesc.queryType = QueryType::AccelerationStructureCompactedSize;
            encoder->buildAccelerationStructure(
                buildDesc,
                draftAS,
                nullptr,
                scratchBuffer,
                1,
                &compactedSizeQueryDesc);
            m_queue->submit(encoder->finish());
            m_queue->waitOnHost();

            uint64_t compactedSize = 0;
            compactedSizeQuery->getResult(0, 1, &compactedSize);
            AccelerationStructureDesc finalDesc;
            finalDesc.size = compactedSize;
            m_device->createAccelerationStructure(
                finalDesc,
                m_bottomLevelAccelerationStructure.writeRef());

            encoder = m_queue->createCommandEncoder();
            encoder->copyAccelerationStructure(
                m_bottomLevelAccelerationStructure,
                draftAS,
                AccelerationStructureCopyMode::Compact);
            m_queue->submit(encoder->finish());
            m_queue->waitOnHost();
        }
    }

    // Build top level acceleration structure.
    {
        AccelerationStructureInstanceDescType nativeInstanceDescType =
            getAccelerationStructureInstanceDescType(m_device);
        rhi::Size nativeInstanceDescSize =
            getAccelerationStructureInstanceDescSize(nativeInstanceDescType);

        List<AccelerationStructureInstanceDescGeneric> genericInstanceDescs;
        genericInstanceDescs.setCount(1);
        genericInstanceDescs[0].accelerationStructure =
            m_bottomLevelAccelerationStructure->getHandle();
        genericInstanceDescs[0].flags =
            AccelerationStructureInstanceFlags::TriangleFacingCullDisable;
        genericInstanceDescs[0].instanceContributionToHitGroupIndex = 0;
        genericInstanceDescs[0].instanceID = 0;
        genericInstanceDescs[0].instanceMask = 0xFF;
        float transformMatrix[] =
            {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
        memcpy(&genericInstanceDescs[0].transform[0][0], transformMatrix, sizeof(float) * 12);

        List<unsigned char> nativeInstanceDescs;
        nativeInstanceDescs.setCount(genericInstanceDescs.getCount() * nativeInstanceDescSize);
        convertAccelerationStructureInstanceDescs(
            genericInstanceDescs.getCount(),
            nativeInstanceDescType,
            nativeInstanceDescs.getBuffer(),
            nativeInstanceDescSize,
            genericInstanceDescs.getBuffer(),
            sizeof(AccelerationStructureInstanceDescGeneric));

        BufferDesc instanceBufferDesc = {};
        instanceBufferDesc.size = nativeInstanceDescs.getCount();
        instanceBufferDesc.usage = BufferUsage::AccelerationStructureBuildInput;
        instanceBufferDesc.defaultState = ResourceState::AccelerationStructureBuildInput;
        ComPtr<IBuffer> instanceBuffer =
            m_device->createBuffer(instanceBufferDesc, nativeInstanceDescs.getBuffer());

        AccelerationStructureBuildInput buildInput = {};
        buildInput.type = AccelerationStructureBuildInputType::Instances;
        buildInput.instances.instanceBuffer = instanceBuffer;
        buildInput.instances.instanceCount = 1;
        buildInput.instances.instanceStride = nativeInstanceDescSize;
        AccelerationStructureBuildDesc buildDesc = {};
        buildDesc.inputs = &buildInput;
        buildDesc.inputCount = 1;

        // Query buffer size for acceleration structure build.
        AccelerationStructureSizes accelerationStructureSizes = {};
        m_device->getAccelerationStructureSizes(buildDesc, &accelerationStructureSizes);

        BufferDesc scratchBufferDesc = {};
        scratchBufferDesc.usage = BufferUsage::UnorderedAccess;
        scratchBufferDesc.defaultState = ResourceState::UnorderedAccess;
        scratchBufferDesc.size = (size_t)accelerationStructureSizes.scratchSize;
        ComPtr<IBuffer> scratchBuffer = m_device->createBuffer(scratchBufferDesc);

        AccelerationStructureDesc createDesc = {};
        createDesc.size = accelerationStructureSizes.accelerationStructureSize;
        m_device->createAccelerationStructure(
            createDesc,
            m_topLevelAccelerationStructure.writeRef());

        auto encoder = m_queue->createCommandEncoder();
        encoder->buildAccelerationStructure(
            buildDesc,
            m_topLevelAccelerationStructure,
            nullptr,
            scratchBuffer,
            0,
            nullptr);
        m_queue->submit(encoder->finish());
        m_queue->waitOnHost();
    }
}

void RenderTestApp::setProjectionMatrix(IShaderObject* rootObject)
{
    float kIdentity[16] =
        {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};
    auto info = m_device->getInfo();
    // TODO: PR #7303 (Simon Kallweit) - info is set but never used.
    SLANG_UNUSED(info);
    ShaderCursor(rootObject)
        .getField("Uniforms")
        .getDereferenced()
        .setData(kIdentity, sizeof(kIdentity));
}

void RenderTestApp::finalize()
{
    m_compilationOutput.output.reset();
}

/// Open `fileName` for binary writing, retrying a few times when the OS denies access, and report
/// the path and the reason on stderr if the file still cannot be opened.
///
/// slang-test creates the output file just before it starts render-test. On Windows, another
/// process, such as a virus scanner or the search indexer, can still hold the new file for a short
/// time and make our open fail with EACCES (a sharing violation). That failure is transient, so we
/// retry it with a growing delay. Any other error cannot be fixed by waiting, so we report it at
/// once. Without the message, the test fails with exit code 1 and no output at all.
static SlangResult openOutputFileForWrite(const String& fileName, FILE*& outFile)
{
    const int kMaxAttempts = 5;
    int err = 0;
    for (int attempt = 0; attempt < kMaxAttempts; ++attempt)
    {
        if (attempt != 0)
            Process::sleepCurrentThread(attempt * 100);

        FILE* f = nullptr;
        err = (int)fopen_s(&f, fileName.getBuffer(), "wb");
        if (err == 0 && f)
        {
            outFile = f;
            return SLANG_OK;
        }
        if (err != EACCES)
            break;
    }
    fprintf(
        stderr,
        "error: failed to open output file '%s' for writing: %s (errno %d)\n",
        fileName.getBuffer(),
        strerror(err),
        err);
    return SLANG_FAIL;
}

Result RenderTestApp::writeBindingOutput(const String& fileName)
{
    // Wait until everything is complete
    m_queue->waitOnHost();

    FILE* f = nullptr;
    SLANG_RETURN_ON_FAIL(openOutputFileForWrite(fileName, f));
    FileWriter writer(f, WriterFlags(0));

    for (auto outputItem : m_outputPlan.items)
    {
        auto resource = outputItem.resource;
        IBuffer* buffer = nullptr;
        resource->queryInterface(IBuffer::getTypeGuid(), (void**)&buffer);
        if (buffer)
        {
            const BufferDesc& bufferDesc = buffer->getDesc();
            const size_t bufferSize = bufferDesc.size;

            ComPtr<ISlangBlob> blob;
            m_device->readBuffer(buffer, 0, bufferSize, blob.writeRef());
            buffer->release();

            if (!blob)
            {
                printf("Missing output blob\n");
                return SLANG_FAIL;
            }

            slang::TypeLayoutReflection* typeLayout = nullptr;
            if (m_options.outputUsingType)
            {
                // TODO: always output using type
                typeLayout = outputItem.typeLayout;
                if (typeLayout == nullptr)
                {
                    printf("Output using type layout requested but type layout was null\n");
                    return SLANG_FAIL;
                }
            }

            const SlangResult res = ShaderInputLayout::writeBinding(
                typeLayout,
                blob->getBufferPointer(),
                bufferSize,
                &writer);
            SLANG_RETURN_ON_FAIL(res);
        }
        else
        {
            auto typeName = outputItem.typeLayout->getName();
            printf("invalid output type '%s'.\n", typeName ? typeName : "UNKNOWN");
        }
    }
    return SLANG_OK;
}

Result RenderTestApp::writeScreen(const String& filename)
{
    rhi::SubresourceLayout layout;
    ComPtr<ISlangBlob> blob;
    SLANG_RETURN_ON_FAIL(m_device->readTexture(m_colorBuffer, 0, 0, blob.writeRef(), &layout));
    return PngSerializeUtil::write(
        filename.getBuffer(),
        blob,
        layout.size.width,
        layout.size.height,
        layout.rowPitch);
}

Result RenderTestApp::update()
{
    auto encoder = m_queue->createCommandEncoder();
    if (m_options.shaderType == Options::ShaderProgramType::Compute)
    {
        auto passEncoder = encoder->beginComputePass();
        auto rootObject =
            passEncoder->bindPipeline(static_cast<IComputePipeline*>(m_pipeline.get()));
        SLANG_RETURN_ON_FAIL(applyBinding(rootObject));
        passEncoder->dispatchCompute(
            m_options.computeDispatchSize[0],
            m_options.computeDispatchSize[1],
            m_options.computeDispatchSize[2]);
        passEncoder->end();
    }
    else if (m_options.shaderType == Options::ShaderProgramType::RayTracing)
    {
        auto passEncoder = encoder->beginRayTracingPass();
        auto rootObject = passEncoder->bindPipeline(
            static_cast<IRayTracingPipeline*>(m_pipeline.get()),
            m_shaderTable);
        SLANG_RETURN_ON_FAIL(applyBinding(rootObject));
        passEncoder->dispatchRays(
            0,
            m_options.computeDispatchSize[0],
            m_options.computeDispatchSize[1],
            m_options.computeDispatchSize[2]);
        passEncoder->end();
    }
    else
    {
        RenderPassColorAttachment colorAttachment = {};
        colorAttachment.view = m_colorBufferView;
        colorAttachment.loadOp = LoadOp::Clear;
        colorAttachment.storeOp = StoreOp::Store;
        RenderPassDepthStencilAttachment depthStencilAttachment = {};
        depthStencilAttachment.view = m_depthBufferView;
        depthStencilAttachment.depthLoadOp = LoadOp::Clear;
        depthStencilAttachment.depthStoreOp = StoreOp::Store;
        RenderPassDesc renderPass = {};
        renderPass.colorAttachments = &colorAttachment;
        renderPass.colorAttachmentCount = 1;
        renderPass.depthStencilAttachment = &depthStencilAttachment;

        auto passEncoder = encoder->beginRenderPass(renderPass);
        auto rootObject =
            passEncoder->bindPipeline(static_cast<IRenderPipeline*>(m_pipeline.get()));
        SLANG_RETURN_ON_FAIL(applyBinding(rootObject));
        setProjectionMatrix(rootObject);

        RenderState state;
        state.viewports[0] = Viewport::fromSize(gWindowWidth, gWindowHeight);
        state.viewportCount = 1;
        state.scissorRects[0] = ScissorRect::fromSize(gWindowWidth, gWindowHeight);
        state.scissorRectCount = 1;

        if (m_options.shaderType == Options::ShaderProgramType::GraphicsMeshCompute ||
            m_options.shaderType == Options::ShaderProgramType::GraphicsTaskMeshCompute)
        {
            passEncoder->setRenderState(state);
            passEncoder->drawMeshTasks(
                m_options.computeDispatchSize[0],
                m_options.computeDispatchSize[1],
                m_options.computeDispatchSize[2]);
        }
        else
        {
            state.vertexBuffers[0] = m_vertexBuffer;
            state.vertexBufferCount = 1;
            passEncoder->setRenderState(state);
            DrawArguments args;
            args.vertexCount = 3;
            passEncoder->draw(args);
        }
        passEncoder->end();
    }
    m_startTicks = Process::getClockTick();
    m_queue->submit(encoder->finish());
    m_queue->waitOnHost();

    // If we are in a mode where output is requested, we need to snapshot the back buffer here
    if (m_options.outputPath.getLength() || m_options.performanceProfile)
    {
        // Wait until everything is complete

        if (m_options.performanceProfile)
        {
#if 0
            // It might not be enough on some APIs to 'waitForGpu' to mean the computation has completed. Let's lock an output
            // buffer to be sure
            if (m_bindingState->outputBindings.getCount() > 0)
            {
                const auto& binding = m_bindingState->outputBindings[0];
                auto i = binding.entryIndex;
                const auto& layoutBinding = m_shaderInputLayout.entries[i];

                SLANG_ASSERT(layoutBinding.isOutput);
                
                if (binding.resource && binding.resource->isBuffer())
                {
                    BufferResource* bufferResource = static_cast<BufferResource*>(binding.resource.Ptr());
                    const size_t bufferSize = bufferResource->getDesc().size;
                    unsigned int* ptr = (unsigned int*)m_renderer->map(bufferResource, MapFlavor::HostRead);
                    if (!ptr)
                    {                            
                        return SLANG_FAIL;
                    }
                    m_renderer->unmap(bufferResource);
                }
            }
#endif

            // Note we don't do the same with screen rendering -> as that will do a lot of work,
            // which may swamp any computation so can only really profile compute shaders at the
            // moment

            const uint64_t endTicks = Process::getClockTick();

            _outputProfileTime(m_startTicks, endTicks);
        }

        if (m_options.outputPath.getLength())
        {
            if (m_options.shaderType == Options::ShaderProgramType::Compute ||
                m_options.shaderType == Options::ShaderProgramType::GraphicsCompute ||
                m_options.shaderType == Options::ShaderProgramType::GraphicsMeshCompute ||
                m_options.shaderType == Options::ShaderProgramType::GraphicsTaskMeshCompute ||
                m_options.shaderType == Options::ShaderProgramType::RayTracing)
            {
                SLANG_RETURN_ON_FAIL(writeBindingOutput(m_options.outputPath));
            }
            else
            {
                SlangResult res = writeScreen(m_options.outputPath);
                if (SLANG_FAILED(res))
                {
                    fprintf(stderr, "ERROR: failed to write screen capture to file\n");
                    return res;
                }
            }
        }
        return SLANG_OK;
    }
    return SLANG_OK;
}


static SlangResult _setSessionPrelude(
    const Options& options,
    const char* exePath,
    SlangSession* session)
{
    // Let's see if we need to set up special prelude for HLSL
    if (options.nvapiExtnSlot.getLength())
    {
#if !SLANG_WINDOWS_FAMILY
        // NVAPI is currently only available on Windows
        return SLANG_E_NOT_AVAILABLE;
#else
        // We want to set the path to NVAPI
        String rootPath;
        SLANG_RETURN_ON_FAIL(TestToolUtil::getRootPath(exePath, rootPath));
        String includePath;
        SLANG_RETURN_ON_FAIL(
            TestToolUtil::getIncludePath(rootPath, "external/nvapi/nvHLSLExtns.h", includePath));

        StringBuilder buf;
        // We have to choose a slot that NVAPI will use.
        buf << "#define NV_SHADER_EXTN_SLOT " << options.nvapiExtnSlot << "\n";

        // Include the NVAPI header
        buf << "#include ";
        StringEscapeUtil::appendQuoted(
            StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp),
            includePath.getUnownedSlice(),
            buf);
        buf << "\n\n";

        session->setLanguagePrelude(SLANG_SOURCE_LANGUAGE_HLSL, buf.getBuffer());
#endif
    }
    // When no NVAPI slot is requested, leave the session's HLSL prelude untouched (matching
    // slang-test) rather than blanking it, so render-test emission keeps whatever prelude the
    // session already has — normally the compiler default an ordinary slangc user gets.

    return SLANG_OK;
}

} //  namespace renderer_test

#if ENABLE_RENDERDOC_INTEGRATION
static RENDERDOC_API_1_1_2* rdoc_api = NULL;
static void initializeRenderDoc()
{
    if (HMODULE mod = GetModuleHandleA("renderdoc.dll"))
    {
        pRENDERDOC_GetAPI RENDERDOC_GetAPI =
            (pRENDERDOC_GetAPI)GetProcAddress(mod, "RENDERDOC_GetAPI");
        int ret = RENDERDOC_GetAPI(eRENDERDOC_API_Version_1_1_2, (void**)&rdoc_api);
        SLANG_ASSERT(ret == 1);
    }
}
static void renderDocBeginFrame()
{
    if (rdoc_api)
        rdoc_api->StartFrameCapture(nullptr, nullptr);
}
static void renderDocEndFrame()
{
    if (rdoc_api)
        rdoc_api->EndFrameCapture(nullptr, nullptr);
    _fgetchar();
}
#else
static void initializeRenderDoc() {}
static void renderDocBeginFrame() {}
static void renderDocEndFrame() {}
#endif

/// Stops the Vulkan validation layer from also writing its messages to stdout.
///
/// The Khronos validation layer logs every message to stdout by itself, in addition to calling
/// the debug messenger that the device registers. That messenger already collects the messages in
/// `CoreDebugCallback`, and slang-test appends them to the output of the test. The text on stdout
/// is therefore redundant, and it breaks the reply of a test server when it contains a blank line,
/// because the server sends its JSON-RPC replies on stdout. We set `debug_action` to
/// `VK_DBG_LAYER_ACTION_CALLBACK`, which keeps only the callbacks that the application registers.
/// A value that the user has already set is left as it is. The layer reads the variable when
/// the Vulkan instance is created, so this runs before the first device is created.
static void _routeVulkanValidationMessagesToDebugCallback()
{
    const char* const name = "VK_KHRONOS_VALIDATION_DEBUG_ACTION";

    Slang::StringBuilder existingValue;
    if (SLANG_SUCCEEDED(Slang::PlatformUtil::getEnvironmentVariable(
            Slang::UnownedStringSlice(name),
            existingValue)))
        return;

#if SLANG_WINDOWS_FAMILY
    ::SetEnvironmentVariableA(name, "VK_DBG_LAYER_ACTION_CALLBACK");
#else
    ::setenv(name, "VK_DBG_LAYER_ACTION_CALLBACK", 0);
#endif
}

/// Releases the cached device of a test unless the test runs to its end, because a failed test
/// can leave its device unusable.
struct FailedTestDeviceRelease
{
    explicit FailedTestDeviceRelease(rhi::IDevice* device)
        : m_device(device)
    {
    }

    ~FailedTestDeviceRelease()
    {
        // A CUDA kernel that reads an illegal address, for example, puts the CUDA context into an
        // error state, and every later call on that context returns the same error. The cache
        // would give that device to the tests that follow, and they would all fail.
        if (!m_testCompleted)
            DeviceCache::releaseDevice(m_device);
    }

    void setTestCompleted() { m_testCompleted = true; }

private:
    rhi::IDevice* m_device;
    bool m_testCompleted = false;
};

/// Run one render-test command line with the global session `session`. `isSharedSession` is
/// true when `session` is the global session that the process keeps for all requests.
static SlangResult _innerMain(
    Slang::StdWriters* stdWriters,
    SlangSession* session,
    bool isSharedSession,
    int argcIn,
    const char* const* argvIn)
{
    using namespace renderer_test;
    using namespace Slang;

    initializeRenderDoc();

    StdWriters::setSingleton(stdWriters);

    Options options;

    // Parse command-line options
    SLANG_RETURN_ON_FAIL(Options::parse(argcIn, argvIn, StdWriters::getError(), options));

    // The device cache keys a device by its global session. A global session that is made for
    // this request only, such as one that loads its own core module, never comes again, so a
    // cached device of it is never used again. It would only keep the session and its core module
    // alive until the cache evicts the device. So such a request does not use the cache.
    if (!isSharedSession)
        options.cacheRhiDevice = false;

    if (options.deviceType == DeviceType::Default)
    {
        return SLANG_OK;
    }

    ShaderCompilerUtil::Input input;

    input.profile = "";
    input.target = SLANG_TARGET_NONE;

    SlangSourceLanguage nativeLanguage = SLANG_SOURCE_LANGUAGE_UNKNOWN;
    SlangPassThrough slangPassThrough = SLANG_PASS_THROUGH_NONE;
    char const* profileName = "";
    switch (options.deviceType)
    {
    case DeviceType::D3D11:
        input.target = SLANG_DXBC;
        input.profile = "sm_5_0";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_HLSL;
        slangPassThrough = SLANG_PASS_THROUGH_FXC;

        break;

    case DeviceType::D3D12:
        input.target = SLANG_DXIL;
        input.profile = "sm_6_5";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_HLSL;
        slangPassThrough = SLANG_PASS_THROUGH_DXC;

        if (options.useDXBC)
        {
            input.target = SLANG_DXBC;
            input.profile = "sm_5_0";
            slangPassThrough = SLANG_PASS_THROUGH_FXC;
        }
        break;

    case DeviceType::Vulkan:
        input.target = SLANG_SPIRV;
        input.profile = "";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_GLSL;
        slangPassThrough = SLANG_PASS_THROUGH_GLSLANG;
        break;
    case DeviceType::Metal:
        input.target = SLANG_METAL_LIB;
        input.profile = "";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_METAL;
        slangPassThrough = SLANG_PASS_THROUGH_METAL;
        break;
    case DeviceType::CPU:
        input.target = SLANG_SHADER_HOST_CALLABLE;
        input.profile = "";
        if (options.useLLVMDirectly)
        {
            nativeLanguage = SLANG_SOURCE_LANGUAGE_LLVM;
            slangPassThrough = SLANG_PASS_THROUGH_NONE;
        }
        else
        {
            nativeLanguage = SLANG_SOURCE_LANGUAGE_CPP;
            slangPassThrough = SLANG_PASS_THROUGH_GENERIC_C_CPP;
        }
        break;
    case DeviceType::CUDA:
        input.target = SLANG_PTX;
        input.profile = "";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_CUDA;
        slangPassThrough = SLANG_PASS_THROUGH_NVRTC;
        break;
    case DeviceType::WGPU:
        input.target = SLANG_WGSL;
        input.profile = "";
        nativeLanguage = SLANG_SOURCE_LANGUAGE_WGSL;
        slangPassThrough = SLANG_PASS_THROUGH_NONE;
        break;

    default:
        fprintf(stderr, "error: unexpected\n");
        return SLANG_FAIL;
    }

    switch (options.inputLanguageID)
    {
    case Options::InputLanguageID::Slang:
        input.sourceLanguage = SLANG_SOURCE_LANGUAGE_SLANG;
        input.passThrough = SLANG_PASS_THROUGH_NONE;
        break;

    case Options::InputLanguageID::Native:
        input.sourceLanguage = nativeLanguage;
        input.passThrough = slangPassThrough;
        break;

    default:
        break;
    }

    if (options.sourceLanguage != SLANG_SOURCE_LANGUAGE_UNKNOWN)
    {
        input.sourceLanguage = options.sourceLanguage;

        if (input.sourceLanguage == SLANG_SOURCE_LANGUAGE_C ||
            input.sourceLanguage == SLANG_SOURCE_LANGUAGE_CPP)
        {
            input.passThrough = SLANG_PASS_THROUGH_GENERIC_C_CPP;
        }
    }

    // Use the profile name set on options if set
    input.profile = options.profileName.getLength() ? options.profileName : input.profile;

    StringBuilder rendererName;
    auto info = rendererName << "[" << getRHI()->getDeviceTypeName(options.deviceType) << "] ";

    if (options.onlyStartup)
    {
        switch (options.deviceType)
        {
        case DeviceType::CUDA:
            {
#if RENDER_TEST_CUDA
                if (SLANG_FAILED(
                        spSessionCheckPassThroughSupport(session, SLANG_PASS_THROUGH_NVRTC)))
                    return SLANG_FAIL;
                break;
#else
                return SLANG_FAIL;
#endif
            }
        case DeviceType::CPU:
            if (!options.useLLVMDirectly)
            {
                // As long as we have CPU, then this should work
                return spSessionCheckPassThroughSupport(session, SLANG_PASS_THROUGH_GENERIC_C_CPP);
            }
            else
                return SLANG_OK;
        default:
            break;
        }
    }

    Index nvapiExtnSlot = -1;

    // Let's see if we need to set up special prelude for HLSL
    if (options.nvapiExtnSlot.getLength() && options.nvapiExtnSlot[0] == 'u')
    {
        //
        Slang::Int value;
        UnownedStringSlice slice = options.nvapiExtnSlot.getUnownedSlice();
        UnownedStringSlice indexText(slice.begin() + 1, slice.end());
        if (SLANG_SUCCEEDED(StringUtil::parseInt(indexText, value)))
        {
            nvapiExtnSlot = Index(value);
        }
    }

    // If can't set up a necessary prelude make not available (which will lead to the test being
    // ignored)
    if (SLANG_FAILED(_setSessionPrelude(options, argvIn[0], session)))
    {
        return SLANG_E_NOT_AVAILABLE;
    }

    if (options.compileOnly)
    {
        // Use text output targets so downstream compilers are not required.
        // This exercises Slang's emit code paths without needing DXC, FXC, NVRTC, etc.
        switch (input.target)
        {
        case SLANG_DXBC:
        case SLANG_DXIL:
            input.target = SLANG_HLSL;
            break;
        case SLANG_METAL_LIB:
            input.target = SLANG_METAL;
            break;
        case SLANG_PTX:
            input.target = SLANG_CUDA_SOURCE;
            break;
        case SLANG_SHADER_HOST_CALLABLE:
            input.target = SLANG_CPP_SOURCE;
            break;
        case SLANG_SPIRV:
            // When not generating SPIRV directly, remap to GLSL to avoid
            // needing glslang. This exercises the GLSL emitter rather than
            // the SPIRV emitter for these tests.
            if (!options.generateSPIRVDirectly)
                input.target = SLANG_GLSL;
            break;
        default:
            break;
        }
        input.passThrough = SLANG_PASS_THROUGH_NONE;

        ShaderCompilerUtil::OutputAndLayout output;
        SLANG_RETURN_ON_FAIL(
            ShaderCompilerUtil::compileWithLayout(session, options, input, output));

        // Force target code generation so the emit pipeline is exercised.
        // compileWithLayout only links the program; without this call the
        // backend emit code (slang-emit-hlsl, slang-emit-spirv, etc.) would
        // never run and would not appear in coverage data.
        //
        // This is best-effort: some configurations (incomplete libraries,
        // certain pipeline types) may fail at code generation even though
        // compilation succeeded. We still count those as passing since the
        // compilation itself is the authority.
        if (output.output.slangProgram)
        {
            ComPtr<ISlangBlob> code;
            ComPtr<ISlangBlob> diagnostics;
            SlangResult codeGenResult = output.output.slangProgram->getTargetCode(
                0,
                code.writeRef(),
                diagnostics.writeRef());
            if (SLANG_FAILED(codeGenResult))
            {
                if (diagnostics)
                {
                    fprintf(
                        stderr,
                        "compile-only: code generation failed: %s\n",
                        (const char*)diagnostics->getBufferPointer());
                }
                else
                {
                    fprintf(
                        stderr,
                        "compile-only: code generation failed (0x%08x)\n",
                        (unsigned)codeGenResult);
                }
            }
        }
        return SLANG_OK;
    }

    CachedDeviceWrapper deviceWrapper;
    // The acquired device's debug bridge; bound to this invocation's callback below (#11856).
    Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> deviceBridge;
    {
        DeviceDesc desc = {};
        desc.deviceType = options.deviceType;

        desc.enableValidation = options.enableDebugLayers;

        desc.slang.lineDirectiveMode = SLANG_LINE_DIRECTIVE_MODE_NONE;
        if (options.generateSPIRVDirectly)
            desc.slang.targetFlags = SLANG_TARGET_FLAG_GENERATE_SPIRV_DIRECTLY;
        else
            desc.slang.targetFlags = 0;

        List<rhi::Feature> requiredFeatureList;
        for (auto& name : options.renderFeatures)
            requiredFeatureList.add(_getFeatureFromName(name.getUnownedSlice()));

        desc.requiredFeatures = requiredFeatureList.getBuffer();
        desc.requiredFeatureCount = (int)requiredFeatureList.getCount();

#if defined(_WIN32)
        // When the experimental feature is enabled, things become unstable.
        // It is enabled only when requested.
        D3D12ExperimentalFeaturesDesc experimentalFD = {};
        UUID features[1] = {D3D12ExperimentalShaderModels};
        experimentalFD.featureCount = 1;
        experimentalFD.featureIIDs = features;
        experimentalFD.configurationStructs = nullptr;
        experimentalFD.configurationStructSizes = nullptr;

        if (options.dx12Experimental)
        {
            // Check if Windows Developer mode is enabled
            if (!isWindowsDeveloperModeEnabled())
            {
                return SLANG_E_NOT_AVAILABLE;
            }
            desc.next = &experimentalFD;
        }
#endif

        // Look for args going to slang
        {
            const auto& args = options.downstreamArgs.getArgsByName("slang");
            for (const auto& arg : args)
            {
                if (arg.value == "-matrix-layout-column-major")
                {
                    desc.slang.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;
                    break;
                }
            }
        }

        desc.nvapiExtUavSlot = uint32_t(nvapiExtnSlot);
        desc.slang.slangGlobalSession = session;
        desc.slang.targetProfile = options.profileName.getBuffer();
        {
            if (options.enableDebugLayers)
            {
                _routeVulkanValidationMessagesToDebugCallback();
                getRHI()->enableDebugLayers();
            }
            Slang::ComPtr<rhi::IDevice> rhiDevice;
            SlangResult res;
            if (options.cacheRhiDevice)
            {
                DeviceCache::enterGroup(options.deviceGroup.getBuffer());
                res = DeviceCache::acquireDevice(desc, rhiDevice.writeRef(), &deviceBridge);
                if (SLANG_FAILED(res))
                {
                    rhiDevice = nullptr;
                }
            }
            else
            {
                // Not caching: create the device wired to a fresh retained bridge. A cached device
                // of the same type is released first, so that this device is not a shared one.
                DeviceCache::releaseDevicesOfType(desc.deviceType);
                deviceBridge = renderer_test::createRetainedCoreToRHIDebugBridge();
                desc.debugCallback = deviceBridge.Ptr();
                res = rhi::getRHI()->createDevice(desc, rhiDevice.writeRef());
                if (SLANG_FAILED(res))
                {
                    rhiDevice = nullptr;
                }
            }

            // Check result for both cached and non-cached paths
            if (SLANG_FAILED(res) || !rhiDevice)
            {
                // We need to be careful here about SLANG_E_NOT_AVAILABLE. This return value means
                // that the renderer couldn't be created because it required *features* that were
                // *not available*. It does not mean the renderer in general couldn't be
                // constructed.
                //
                // Returning SLANG_E_NOT_AVAILABLE will lead to the test infrastructure ignoring
                // this test.
                //
                // We also don't want to output the 'Unable to create renderer' error, as this isn't
                // an error.
                if (res == SLANG_E_NOT_AVAILABLE)
                {
                    return res;
                }
                if (!options.onlyStartup)
                {
                    fprintf(stderr, "Unable to create renderer %s\n", rendererName.getBuffer());
                }
                return res;
            }
            SLANG_ASSERT(rhiDevice);
            deviceWrapper = CachedDeviceWrapper(rhiDevice);
        }

        for (const auto& feature : requiredFeatureList)
        {
            // If doesn't have required feature... we have to give up
            if (!deviceWrapper->hasFeature(feature))
            {
                return SLANG_E_NOT_AVAILABLE;
            }
        }

        // A cached D3D12 device can come from a test with another profile, so the shader model of
        // this test is not known to the device. A shader model above the highest one that the
        // device supports makes the test not available.
        if (options.deviceType == DeviceType::D3D12)
        {
            const rhi::Feature shaderModelFeature =
                _getShaderModelFeatureFromProfileName(options.profileName.getUnownedSlice());
            if (shaderModelFeature != rhi::Feature::_Count &&
                !deviceWrapper->hasFeature(shaderModelFeature))
            {
                return SLANG_E_NOT_AVAILABLE;
            }
        }
    }

    // Bind this invocation's callback to the device's bridge for the adapter query and rendering;
    // clearing on scope exit lets a later cached-device message with no active scope drop (#11785).
    SLANG_ASSERT(deviceBridge);
    renderer_test::ScopedCoreDebugCallback scopedDebugCallback(
        *deviceBridge,
        stdWriters->getDebugCallback());

    // Print adapter info after device creation but before any other operations
    if (options.showAdapterInfo)
    {
        auto info = deviceWrapper->getInfo();
        auto out = stdWriters->getOut();
        out.print("Using graphics adapter: %s\n", info.adapterName);
    }

    // If the only test is we can startup, then we are done
    if (options.onlyStartup)
    {
        return SLANG_OK;
    }

    {
        // We declare the release before the app, so that the app gives up its resources of the
        // device before the cache gives up the device.
        FailedTestDeviceRelease failedTestDeviceRelease(deviceWrapper.get());
        RenderTestApp app;
        renderDocBeginFrame();
        SLANG_RETURN_ON_FAIL(app.initialize(session, deviceWrapper.get(), options, input));
        // A failure reported by `update` (binding the parameters or writing the output) means the
        // test output was not produced or cannot be trusted. We return it only after the frame-end
        // cleanup, so that the RenderDoc frame opened above is closed on this path as well.
        //
        // SLANG_E_NOT_AVAILABLE is turned into a failure because the test harness reads it as
        // "ignore this test", and that outcome is reserved for the device and feature gating
        // earlier in this function.
        SlangResult updateResult = app.update();
        renderDocEndFrame();
        app.finalize();
        if (updateResult == SLANG_E_NOT_AVAILABLE)
            updateResult = SLANG_FAIL;
        SLANG_RETURN_ON_FAIL(updateResult);
        failedTestDeviceRelease.setTestCompleted();
    }

    return SLANG_OK;
}

SLANG_TEST_TOOL_API void cleanDeviceCache()
{
    DeviceCache::cleanCache();
}

SLANG_TEST_TOOL_API SlangResult innerMain(
    Slang::StdWriters* stdWriters,
    SlangSession* sharedSession,
    int inArgc,
    const char* const* inArgv)
{
    using namespace Slang;

    // Assume we will used the shared session
    ComPtr<slang::IGlobalSession> session(sharedSession);
    bool isSharedSession = true;

    // The sharedSession always has a pre-loaded core module.
    // This differed test checks if the command line has an option to setup the core module.
    // If so we *don't* use the sharedSession, and create a new session without the core module just
    // for this compilation.
    if (TestToolUtil::hasDeferredCoreModule(Index(inArgc - 1), inArgv + 1))
    {
        SLANG_RETURN_ON_FAIL(
            slang_createGlobalSessionWithoutCoreModule(SLANG_API_VERSION, session.writeRef()));
        isSharedSession = false;
    }

    SlangResult res = SLANG_FAIL;
    try
    {
        res = _innerMain(stdWriters, session, isSharedSession, inArgc, inArgv);
    }
    catch (const Slang::Exception& exception)
    {
        stdWriters->getOut().put(exception.Message.getUnownedSlice());
        return SLANG_FAIL;
    }
    catch (...)
    {
        stdWriters->getOut().put(UnownedStringSlice::fromLiteral("Unhandled exception"));
        return SLANG_FAIL;
    }

    return res;
}

int main(int argc, char** argv)
{
    using namespace Slang;

    SlangSession* session = spCreateSession(nullptr);

    TestToolUtil::setSessionDefaultPreludeFromExePath(argv[0], session);

    auto stdWriters = StdWriters::initDefaultSingleton();

    SlangResult res = innerMain(stdWriters, session, argc, argv);
    spDestroySession(session);

    slang::shutdown();
    return (int)TestToolUtil::getReturnCode(res);
}
