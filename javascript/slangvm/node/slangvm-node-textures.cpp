// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "slangvm-node-textures.h"

#define VK_USE_PLATFORM_WIN32_KHR
#include <d3d11.h>
#include <dxgi1_2.h>
#include <vulkan/vulkan.h>
#include <wrl/client.h>

namespace Slang::HGVM
{
// Allocate on the same adapter as the Vulkan device. D3D11 creates a resource
// Chromium can import, while Vulkan writes to the very same allocation.
struct SharedTexturePool::Impl
{
    enum class Ownership
    {
        Initial,
        Graphics,
        External,
        Lost,
    };

    struct Slot
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        HANDLE handle = nullptr;
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        rhi::ComPtr<rhi::ITexture> target;
        // Acquisition runs asynchronously, so release needs its own command buffer.
        VkCommandBuffer barriers[2] = {};
        VkFence fence = VK_NULL_HANDLE;
        Ownership owner = Ownership::Initial;
    };

    rhi::ComPtr<rhi::IDevice> device;
    rhi::ComPtr<rhi::ICommandQueue> graphics;
    Microsoft::WRL::ComPtr<ID3D11Device> dx;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    VkDevice vk = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkCommandPool commands = VK_NULL_HANDLE;
    unsigned family = 0;
    Slot slots[kCount];
    uint32_t vendorId = 0;
    uint32_t deviceId = 0;

    explicit Impl(rhi::IDevice* device)
        : device(device), graphics(device->getQueue(rhi::QueueType::Graphics))
    {
    }

    ~Impl()
    {
        if (commands)
        {
            // RHI borrows each image but owns its cached Vulkan views. Drop the
            // wrappers, then retire deferred deletions and any submissions left
            // by an invocation that exited between acquire and release.
            for (auto& slot : slots)
                slot.target.setNull();
            graphics->waitOnHost();
            vkDestroyCommandPool(vk, commands, nullptr);
        }
        for (auto& slot : slots)
        {
            if (slot.fence)
                vkDestroyFence(vk, slot.fence, nullptr);
            if (slot.image)
                vkDestroyImage(vk, slot.image, nullptr);
            if (slot.memory)
                vkFreeMemory(vk, slot.memory, nullptr);
            if (slot.handle)
                CloseHandle(slot.handle);
        }
    }

    static constexpr auto handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D11_TEXTURE_BIT;
    static constexpr auto usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

    bool setupVulkan(const rhi::DeviceNativeHandles& n, LUID& luid)
    {
        gpu = (VkPhysicalDevice)n.handles[1].value;
        vk = (VkDevice)n.handles[2].value;
        rhi::NativeHandle h;
        if (SLANG_FAILED(graphics->getNativeHandle(&h)))
            return false;
        queue = (VkQueue)h.value;
        VkPhysicalDeviceIDProperties id = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 props = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
        vkGetPhysicalDeviceProperties2(gpu, &props);
        if (!id.deviceLUIDValid)
            return false;
        memcpy(&luid, id.deviceLUID, sizeof(luid));

        VkPhysicalDeviceExternalImageFormatInfo ext = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO,
            nullptr,
            handleType};
        VkPhysicalDeviceImageFormatInfo2 fi = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2,
            &ext};
        fi.format = format;
        fi.type = VK_IMAGE_TYPE_2D;
        fi.usage = usage;
        VkExternalImageFormatProperties external = {
            VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};
        VkImageFormatProperties2 fp = {VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2, &external};
        if (vkGetPhysicalDeviceImageFormatProperties2(gpu, &fi, &fp) != VK_SUCCESS ||
            !(external.externalMemoryProperties.externalMemoryFeatures &
              VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT))
            return false;

        // Slang RHI uses the first graphics + compute family and queue zero.
        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
        auto queues = std::make_unique<VkQueueFamilyProperties[]>(count);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, queues.get());
        constexpr auto want = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
        while (family < count && (queues[family].queueFlags & want) != want)
            ++family;
        if (family == count)
            return false;
        VkQueue q;
        vkGetDeviceQueue(vk, family, 0, &q);
        if (q != queue)
            return false;
        VkCommandPoolCreateInfo pi = {
            VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            nullptr,
            VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            family};
        return vkCreateCommandPool(vk, &pi, nullptr, &commands) == VK_SUCCESS;
    }

    bool importVulkan(Slot& slot, UINT width, UINT height)
    {
        VkExternalMemoryImageCreateInfo emi = {
            VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
            nullptr,
            handleType};
        VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &emi};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.extent = {width, height, 1};
        ci.format = format;
        ci.mipLevels = ci.arrayLayers = 1;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = usage;
        if (vkCreateImage(vk, &ci, nullptr, &slot.image) != VK_SUCCESS)
            return false;
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(vk, slot.image, &req);
        auto query = (PFN_vkGetMemoryWin32HandlePropertiesKHR)vkGetDeviceProcAddr(
            vk,
            "vkGetMemoryWin32HandlePropertiesKHR");
        VkMemoryWin32HandlePropertiesKHR hp = {
            VK_STRUCTURE_TYPE_MEMORY_WIN32_HANDLE_PROPERTIES_KHR};
        if (!query || query(vk, handleType, slot.handle, &hp) != VK_SUCCESS)
            return false;
        VkMemoryDedicatedAllocateInfo dedicated = {
            VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,
            nullptr,
            slot.image};
        VkImportMemoryWin32HandleInfoKHR importInfo = {
            VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR,
            &dedicated,
            handleType,
            slot.handle};
        VkMemoryAllocateInfo alloc = {
            VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            &importInfo,
            req.size};
        auto bits = req.memoryTypeBits & hp.memoryTypeBits;
        if (!bits)
            return false;
        while (!(bits & (1u << alloc.memoryTypeIndex)))
            ++alloc.memoryTypeIndex;
        VkCommandBufferAllocateInfo ai = {
            VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            nullptr,
            commands,
            VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            2};
        VkFenceCreateInfo fc = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        return vkAllocateMemory(vk, &alloc, nullptr, &slot.memory) == VK_SUCCESS &&
               vkBindImageMemory(vk, slot.image, slot.memory, 0) == VK_SUCCESS &&
               vkAllocateCommandBuffers(vk, &ai, slot.barriers) == VK_SUCCESS &&
               vkCreateFence(vk, &fc, nullptr, &slot.fence) == VK_SUCCESS;
    }

    bool initialize(rhi::TextureDesc desc)
    {
        const bool srgb = desc.format == rhi::Format::RGBA8UnormSrgb;
        format = srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
        // RHI starts and ends its submissions in this layout. A CPU readback
        // uses CopySource only for the duration of the readTexture call.
        desc.defaultState = rhi::ResourceState::RenderTarget;
        rhi::DeviceNativeHandles n;
        if (!graphics || SLANG_FAILED(device->getNativeDeviceHandles(&n)))
            return false;
        LUID luid;
        if (!setupVulkan(n, luid))
            return false;

        Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
            return false;
        Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
        DXGI_ADAPTER_DESC1 info;
        for (UINT i = 0;; ++i)
        {
            if (FAILED(factory->EnumAdapters1(i, adapter.ReleaseAndGetAddressOf())) ||
                FAILED(adapter->GetDesc1(&info)))
                return false;
            if (memcmp(&info.AdapterLuid, &luid, sizeof(luid)) == 0)
                break;
        }
        if (FAILED(D3D11CreateDevice(
                adapter.Get(),
                D3D_DRIVER_TYPE_UNKNOWN,
                nullptr,
                0,
                nullptr,
                0,
                D3D11_SDK_VERSION,
                &dx,
                nullptr,
                nullptr)))
            return false;
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = desc.size.width;
        td.Height = desc.size.height;
        td.MipLevels = td.ArraySize = td.SampleDesc.Count = 1;
        td.Format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        td.MiscFlags = D3D11_RESOURCE_MISC_SHARED_NTHANDLE | D3D11_RESOURCE_MISC_SHARED;
        for (auto& slot : slots)
        {
            Microsoft::WRL::ComPtr<IDXGIResource1> resource;
            if (FAILED(dx->CreateTexture2D(&td, nullptr, &slot.texture)) ||
                FAILED(slot.texture.As(&resource)) ||
                FAILED(resource->CreateSharedHandle(
                    nullptr,
                    DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE,
                    nullptr,
                    &slot.handle)))
                return false;
            if (!importVulkan(slot, td.Width, td.Height))
                return false;
            rhi::NativeHandle native = {rhi::NativeHandleType::VkImage, uint64_t(slot.image)};
            if (SLANG_FAILED(
                    device->createTextureFromNativeHandle(native, desc, slot.target.writeRef())))
                return false;
        }
        vendorId = info.VendorId;
        deviceId = info.DeviceId;
        return true;
    }

    // Raw ownership submissions use the same graphics queue as HGVM. Acquisition
    // is ordered before rendering without a CPU wait. The release fence covers
    // both barriers and the intervening RHI work before exposing the NT handle.
    bool transfer(Slot& slot, Ownership to)
    {
        const bool acquire = to == Ownership::Graphics;
        const auto cmd = slot.barriers[acquire ? 0 : 1];
        VkCommandBufferBeginInfo begin = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        if (vkBeginCommandBuffer(cmd, &begin) != VK_SUCCESS)
            return false;

        VkImageMemoryBarrier barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.image = slot.image;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        if (acquire)
        {
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
            barrier.dstQueueFamilyIndex = family;
            barrier.oldLayout = slot.owner == Ownership::Initial ? VK_IMAGE_LAYOUT_UNDEFINED
                                                                 : VK_IMAGE_LAYOUT_GENERAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.dstAccessMask =
                VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        }
        else
        {
            barrier.srcQueueFamilyIndex = family;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
            barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        }
        vkCmdPipelineBarrier(
            cmd,
            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
            0,
            0,
            nullptr,
            0,
            nullptr,
            1,
            &barrier);
        if (vkEndCommandBuffer(cmd) != VK_SUCCESS)
            return false;

        VkSubmitInfo submit = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        if (!acquire && vkResetFences(vk, 1, &slot.fence) != VK_SUCCESS)
            return false;
        if (vkQueueSubmit(queue, 1, &submit, acquire ? VK_NULL_HANDLE : slot.fence) != VK_SUCCESS)
            return false;
        slot.owner = to;
        if (acquire)
            return true;

        // On timeout, prevent reuse of either command buffer while still in flight.
        constexpr uint64_t timeoutNs = 2'000'000'000;
        if (vkWaitForFences(vk, 1, &slot.fence, VK_TRUE, timeoutNs) != VK_SUCCESS)
        {
            if (vkQueueWaitIdle(queue) != VK_SUCCESS)
                slot.owner = Ownership::Lost;
            return false;
        }
        return true;
    }
};

SharedTexturePool::SharedTexturePool() = default;
SharedTexturePool::~SharedTexturePool() = default;

bool SharedTexturePool::initialize(rhi::IDevice* device, const rhi::TextureDesc& desc)
{
    if (!device || device->getDeviceType() != rhi::DeviceType::Vulkan ||
        desc.type != rhi::TextureType::Texture2D || desc.sampleCount != 1 ||
        desc.arrayLength != 1 || desc.mipCount != 1 ||
        !rhi::is_set(desc.usage, rhi::TextureUsage::RenderTarget) ||
        !rhi::is_set(desc.usage, rhi::TextureUsage::CopySource) ||
        (desc.format != rhi::Format::RGBA8Unorm && desc.format != rhi::Format::RGBA8UnormSrgb))
        return false;
    auto impl = std::make_unique<Impl>(device);
    if (!impl->initialize(desc))
        return false;
    m_impl = std::move(impl);
    return true;
}

rhi::ITexture* SharedTexturePool::acquire(unsigned slot)
{
    if (!m_impl || slot >= kCount)
        return nullptr;
    auto& image = m_impl->slots[slot];
    if (image.owner == Impl::Ownership::Lost)
        return nullptr;
    if (image.owner != Impl::Ownership::Graphics &&
        !m_impl->transfer(image, Impl::Ownership::Graphics))
        return nullptr;
    return image.target.get();
}

bool SharedTexturePool::release(unsigned slot)
{
    if (!m_impl || slot >= kCount)
        return false;
    auto& image = m_impl->slots[slot];
    return image.owner == Impl::Ownership::Graphics &&
           m_impl->transfer(image, Impl::Ownership::External);
}

uint32_t SharedTexturePool::handle(unsigned slot) const
{
    return m_impl && slot < kCount ? HandleToULong(m_impl->slots[slot].handle) : 0;
}

uint32_t SharedTexturePool::vendor() const
{
    return m_impl ? m_impl->vendorId : 0;
}

uint32_t SharedTexturePool::deviceId() const
{
    return m_impl ? m_impl->deviceId : 0;
}
} // namespace Slang::HGVM
