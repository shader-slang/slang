#include "slang-test-device-cache.h"

#include <algorithm>

// Static member accessor functions (Meyer's singleton pattern)
// This ensures proper destruction order - function-local statics are destroyed
// in reverse order of first access, avoiding the static destruction order fiasco
std::mutex& DeviceCache::getMutex()
{
    static std::mutex instance;
    return instance;
}

std::unordered_map<
    DeviceCache::DeviceCacheKey,
    DeviceCache::CachedDevice,
    DeviceCache::DeviceCacheKeyHash>&
DeviceCache::getDeviceCache()
{
    static std::unordered_map<DeviceCacheKey, CachedDevice, DeviceCacheKeyHash> instance;
    return instance;
}

uint64_t& DeviceCache::getNextUseOrder()
{
    static uint64_t instance = 0;
    return instance;
}

bool DeviceCache::DeviceCacheKey::operator==(const DeviceCacheKey& other) const
{
    return deviceType == other.deviceType && enableValidation == other.enableValidation &&
           enableRayTracingValidation == other.enableRayTracingValidation &&
           profileName == other.profileName && targetFlags == other.targetFlags &&
           defaultMatrixLayoutMode == other.defaultMatrixLayoutMode &&
           nvapiExtUavSlot == other.nvapiExtUavSlot &&
           dx12ExperimentalFeatures == other.dx12ExperimentalFeatures &&
           slangGlobalSession == other.slangGlobalSession;
}

std::size_t DeviceCache::DeviceCacheKeyHash::operator()(const DeviceCacheKey& key) const
{
    std::size_t h1 = std::hash<int>{}(static_cast<int>(key.deviceType));
    std::size_t h2 = std::hash<bool>{}(key.enableValidation);
    std::size_t h3 = std::hash<bool>{}(key.enableRayTracingValidation);
    std::size_t h4 = std::hash<std::string>{}(key.profileName);
    std::size_t h5 = std::hash<unsigned int>{}(static_cast<unsigned int>(key.targetFlags));
    std::size_t h6 = std::hash<int>{}(static_cast<int>(key.defaultMatrixLayoutMode));
    std::size_t h7 = std::hash<uint32_t>{}(key.nvapiExtUavSlot);
    std::size_t h8 = std::hash<bool>{}(key.dx12ExperimentalFeatures);
    std::size_t h9 = std::hash<slang::IGlobalSession*>{}(key.slangGlobalSession);

    return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4) ^ (h6 << 5) ^ (h7 << 6) ^ (h8 << 7) ^
           (h9 << 8);
}

DeviceCache::CachedDevice::CachedDevice()
    : lastUseOrder(0)
{
}

void DeviceCache::evictLeastRecentlyUsedDeviceIfNeeded()
{
    auto& deviceCache = getDeviceCache();
    if (deviceCache.size() < MAX_CACHED_DEVICES)
        return;

    // Find the least recently used device to evict
    auto lruIt = deviceCache.end();
    uint64_t smallestUseOrder = UINT64_MAX;

    for (auto it = deviceCache.begin(); it != deviceCache.end(); ++it)
    {
        if (it->second.lastUseOrder < smallestUseOrder)
        {
            smallestUseOrder = it->second.lastUseOrder;
            lruIt = it;
        }
    }

    // Remove the least recently used device - ComPtr will handle the actual device release
    if (lruIt != deviceCache.end())
    {
        deviceCache.erase(lruIt);
    }
}

SlangResult DeviceCache::acquireDevice(
    const rhi::DeviceDesc& desc,
    rhi::IDevice** outDevice,
    Slang::RefPtr<renderer_test::CoreToRHIDebugBridge>* outBridge)
{
    if (!outDevice || !outBridge)
        return SLANG_E_INVALID_ARG;

    *outDevice = nullptr;
    *outBridge = nullptr;

    // CUDA is not cached (crashes); each call gets a fresh device wired to a fresh bridge.
    if (desc.deviceType == rhi::DeviceType::CUDA)
    {
        Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> bridge =
            renderer_test::createRetainedCoreToRHIDebugBridge();
        rhi::DeviceDesc localDesc = desc;
        localDesc.debugCallback = bridge.Ptr();
        SlangResult result = rhi::getRHI()->createDevice(localDesc, outDevice);
        if (SLANG_SUCCEEDED(result))
            *outBridge = bridge;
        return result;
    }

    std::lock_guard<std::mutex> lock(getMutex());
    auto& deviceCache = getDeviceCache();
    auto& nextUseOrder = getNextUseOrder();

    // Create cache key
    DeviceCacheKey key;
    key.deviceType = desc.deviceType;
    key.enableValidation = desc.enableValidation;
    key.enableRayTracingValidation = desc.enableRayTracingValidation;
    key.profileName = desc.slang.targetProfile ? desc.slang.targetProfile : "Unknown";
    key.targetFlags = desc.slang.targetFlags;
    key.defaultMatrixLayoutMode = desc.slang.defaultMatrixLayoutMode;
    key.nvapiExtUavSlot = desc.nvapiExtUavSlot;
    key.dx12ExperimentalFeatures = (desc.next != nullptr);
    key.slangGlobalSession = desc.slang.slangGlobalSession;

    // Check if we have a cached device before evicting anything: a cache hit must never
    // destroy a device, so eviction happens only on a miss, right before inserting a newly
    // created device.
    auto it = deviceCache.find(key);
    if (it != deviceCache.end() && it->second.device)
    {
        // Hit: return the cached device and the bridge it was created with (stored together).
        SLANG_ASSERT(it->second.bridge);
        it->second.lastUseOrder = nextUseOrder++;
        *outDevice = it->second.device.get();
        (*outDevice)->addRef();
        *outBridge = it->second.bridge;
        return SLANG_OK;
    }

    // Miss: create the device wired to a fresh retained bridge, and cache them together so a
    // later hit returns the same bridge.
    Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> bridge =
        renderer_test::createRetainedCoreToRHIDebugBridge();
    rhi::DeviceDesc localDesc = desc;
    localDesc.debugCallback = bridge.Ptr();

    Slang::ComPtr<rhi::IDevice> device;
    SlangResult result = rhi::getRHI()->createDevice(localDesc, device.writeRef());
    if (SLANG_FAILED(result))
    {
        // A failed creation inserts nothing, so it must not evict a working device either.
        return result;
    }

    // Cache the device together with the bridge it was created with, evicting the least
    // recently used entry to make room.
    evictLeastRecentlyUsedDeviceIfNeeded();
    CachedDevice& cached = deviceCache[key];
    cached.device = device;
    cached.bridge = bridge;
    cached.lastUseOrder = nextUseOrder++;

    // Return the device with proper reference counting
    *outDevice = device.get();
    if (*outDevice)
    {
        (*outDevice)->addRef();
    }
    *outBridge = bridge;

    return SLANG_OK;
}


void DeviceCache::cleanCache()
{
    std::lock_guard<std::mutex> lock(getMutex());
    // Bridges stay alive via the process-global retained list, so a late message from a released
    // device still hits a live (cleared) bridge, not freed storage.
    getDeviceCache().clear();
}
