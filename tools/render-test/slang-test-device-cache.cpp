#include "slang-test-device-cache.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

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

DeviceCache::Stats& DeviceCache::getStats()
{
    static Stats instance;
    return instance;
}

std::string& DeviceCache::getGroup()
{
    static std::string instance;
    return instance;
}

bool DeviceCache::DeviceCacheKey::operator==(const DeviceCacheKey& other) const
{
    return deviceType == other.deviceType && enableValidation == other.enableValidation &&
           enableRayTracingValidation == other.enableRayTracingValidation &&
           nvapiExtUavSlot == other.nvapiExtUavSlot &&
           dx12ExperimentalFeatures == other.dx12ExperimentalFeatures &&
           slangGlobalSession == other.slangGlobalSession;
}

std::size_t DeviceCache::DeviceCacheKeyHash::operator()(const DeviceCacheKey& key) const
{
    std::size_t h1 = std::hash<int>{}(static_cast<int>(key.deviceType));
    std::size_t h2 = std::hash<bool>{}(key.enableValidation);
    std::size_t h3 = std::hash<bool>{}(key.enableRayTracingValidation);
    std::size_t h4 = std::hash<uint32_t>{}(key.nvapiExtUavSlot);
    std::size_t h5 = std::hash<bool>{}(key.dx12ExperimentalFeatures);
    std::size_t h6 = std::hash<slang::IGlobalSession*>{}(key.slangGlobalSession);

    return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4) ^ (h6 << 5);
}

DeviceCache::DeviceCacheKey DeviceCache::makeKey(const rhi::DeviceDesc& desc)
{
    const bool isD3D =
        desc.deviceType == rhi::DeviceType::D3D11 || desc.deviceType == rhi::DeviceType::D3D12;

    DeviceCacheKey key;
    key.deviceType = desc.deviceType;
    key.enableValidation = desc.enableValidation;
    key.enableRayTracingValidation = desc.enableRayTracingValidation;
    key.nvapiExtUavSlot = isD3D ? desc.nvapiExtUavSlot : uint32_t(-1);
    key.dx12ExperimentalFeatures =
        desc.deviceType == rhi::DeviceType::D3D12 && desc.next != nullptr;
    key.slangGlobalSession = desc.slang.slangGlobalSession;
    return key;
}

DeviceCache::CachedDevice::CachedDevice()
    : lastUseOrder(0)
{
}

void DeviceCache::evictToFit(int reserve)
{
    auto& deviceCache = getDeviceCache();
    auto& stats = getStats();

    while (!deviceCache.empty() && int(deviceCache.size()) + reserve > MAX_CACHED_DEVICES)
    {
        // Find the least recently used device.
        auto victimIt = deviceCache.begin();
        for (auto it = deviceCache.begin(); it != deviceCache.end(); ++it)
        {
            if (it->second.lastUseOrder < victimIt->second.lastUseOrder)
                victimIt = it;
        }

        // The ComPtr in the entry releases the device. We release it before the caller creates
        // the next device, so the old device is gone before the new one exists.
        deviceCache.erase(victimIt);
        stats.evictions++;
    }
}

void DeviceCache::enterGroup(const char* group)
{
    if (!group || !group[0])
        return;

    std::lock_guard<std::mutex> lock(getMutex());
    auto& currentGroup = getGroup();
    if (currentGroup == group)
        return;

    // The order has moved on to the next group, and the cached devices belong to the groups
    // before. We release them now, so that they do not use the resources of the driver while the
    // tests of the new group run.
    auto& deviceCache = getDeviceCache();
    getStats().evictions += deviceCache.size();
    deviceCache.clear();
    currentGroup = group;
}

void DeviceCache::releaseDevicesOfType(rhi::DeviceType deviceType)
{
    std::lock_guard<std::mutex> lock(getMutex());
    auto& deviceCache = getDeviceCache();
    for (auto it = deviceCache.begin(); it != deviceCache.end();)
    {
        if (it->first.deviceType == deviceType)
        {
            it = deviceCache.erase(it);
            getStats().evictions++;
        }
        else
        {
            ++it;
        }
    }
}

void DeviceCache::releaseDevice(rhi::IDevice* device)
{
    std::lock_guard<std::mutex> lock(getMutex());
    auto& deviceCache = getDeviceCache();
    for (auto it = deviceCache.begin(); it != deviceCache.end(); ++it)
    {
        if (it->second.device.get() == device)
        {
            deviceCache.erase(it);
            getStats().evictions++;
            return;
        }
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

    std::lock_guard<std::mutex> lock(getMutex());
    auto& deviceCache = getDeviceCache();
    auto& nextUseOrder = getNextUseOrder();
    auto& stats = getStats();

    const DeviceCacheKey key = makeKey(desc);

    // Look up the key before we evict anything. A hit must not destroy a device.
    auto it = deviceCache.find(key);
    if (it != deviceCache.end() && it->second.device)
    {
        // Hit: return the cached device and the bridge it was created with (stored together).
        SLANG_ASSERT(it->second.bridge);
        it->second.lastUseOrder = nextUseOrder++;
        stats.hits++;
        *outDevice = it->second.device.get();
        (*outDevice)->addRef();
        *outBridge = it->second.bridge;
        return SLANG_OK;
    }

    stats.misses++;

    // Make room before we create the device. The oldest device must be gone first, because the
    // driver has a small pool of resources that all devices share.
    evictToFit(1);

    // Miss: create the device wired to a fresh retained bridge, and cache them together so a later
    // hit returns the same bridge.
    Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> bridge =
        renderer_test::createRetainedCoreToRHIDebugBridge();
    rhi::DeviceDesc localDesc = desc;
    localDesc.debugCallback = bridge.Ptr();

    Slang::ComPtr<rhi::IDevice> device;
    SlangResult result = rhi::getRHI()->createDevice(localDesc, device.writeRef());
    if (SLANG_FAILED(result))
    {
        return result;
    }

    // Cache the device together with the bridge it was created with.
    CachedDevice& cached = deviceCache[key];
    cached.device = device;
    cached.bridge = bridge;
    cached.lastUseOrder = nextUseOrder++;
    if (deviceCache.size() > stats.peakDevices)
        stats.peakDevices = deviceCache.size();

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

    auto& stats = getStats();
    if (getenv("SLANG_TEST_DEVICE_CACHE_STATS") && (stats.hits || stats.misses))
    {
        fprintf(
            stderr,
            "device-cache: hits=%llu misses=%llu evictions=%llu peak-devices=%llu\n",
            (unsigned long long)stats.hits,
            (unsigned long long)stats.misses,
            (unsigned long long)stats.evictions,
            (unsigned long long)stats.peakDevices);
    }
    stats = Stats();

    getGroup().clear();

    // Bridges stay alive via the process-global retained list, so a late message from a released
    // device still hits a live (cleared) bridge, not freed storage.
    getDeviceCache().clear();
}
