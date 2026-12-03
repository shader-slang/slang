#pragma once

#include "slang-support.h"

#include <mutex>
#include <slang-rhi.h>
#include <unordered_map>
#include <vector>

// Process-wide cache of RHI devices, each stored with the debug bridge it was created with.
// The cache exists for two reasons: reusing devices avoids repeated device creation, which
// corrupts driver state on some Tegra Vulkan drivers after enough create/destroy cycles, and
// capping the live entries (evicting the least recently used at MAX_CACHED_DEVICES) keeps a
// test server inside the machine-wide driver context pool that running several servers in
// parallel would otherwise exhaust. acquireDevice keys entries only by what changes the device
// itself, so one entry serves every compilation setting for an API.
class DeviceCache
{
public:
    struct DeviceCacheKey
    {
        // The key holds only fields that change the device itself. It deliberately omits
        // compiler-facing settings (profile, target flags, matrix layout): render-test compiles
        // the test shader in its own session, and only the D3D12 backend even reads the profile
        // at device creation, which render-test re-checks via hasFeature on reuse. Omitting them
        // keeps one live device per API instead of one per compilation setting, so a test server
        // holds few enough devices to stay inside the machine-wide driver context pool.
        rhi::DeviceType deviceType;
        bool enableValidation;
        bool enableRayTracingValidation;
        uint32_t nvapiExtUavSlot;
        bool dx12ExperimentalFeatures;

        // A device compiles with the global session it was created with, so it is reusable only
        // for that session (render-test makes a separate one for tests that load their own core
        // module). The device holds a reference to it, so the pointer stays unique while cached.
        slang::IGlobalSession* slangGlobalSession;

        bool operator==(const DeviceCacheKey& other) const;
    };

    struct DeviceCacheKeyHash
    {
        std::size_t operator()(const DeviceCacheKey& key) const;
    };

    // Hit/miss/eviction counters for a process's cache. They observe device churn when running
    // with several test servers; CUDA devices are not cached and are not counted. `misses` counts
    // lookup misses, including creation attempts that subsequently fail — a failed creation
    // inserts nothing but still bumped `misses`, so `misses` measures churn, not entry count.
    struct Counters
    {
        uint64_t hits = 0;
        uint64_t misses = 0;
        uint64_t evictions = 0;
    };

    struct CachedDevice
    {
        Slang::ComPtr<rhi::IDevice> device;

        // The bridge this device was created with (as desc.debugCallback); a cached device cannot
        // be re-pointed, so acquireDevice returns this exact bridge on reuse (see #11856).
        Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> bridge;

        // Monotonic stamp of the last acquire that used this entry, assigned at insertion and
        // refreshed on every cache hit; the cache evicts the entry with the smallest stamp, i.e.
        // the least recently used one.
        uint64_t lastUseOrder;

        CachedDevice();
    };

private:
    static constexpr int MAX_CACHED_DEVICES = 10;

    // Use function-local statics to control destruction order (Meyer's singleton pattern)
    static std::mutex& getMutex();
    static std::unordered_map<DeviceCacheKey, CachedDevice, DeviceCacheKeyHash>& getDeviceCache();
    static uint64_t& getNextUseOrder();

    static void evictLeastRecentlyUsedDeviceIfNeeded();

    static Counters& getCounters();

public:
    // Acquires or reuses a device for `desc` and returns the bridge it is wired to via `outBridge`
    // (both out-params required). A reused device returns its original bridge, so the caller can
    // bind to the bridge the device actually uses (see #11856).
    static SlangResult acquireDevice(
        const rhi::DeviceDesc& desc,
        rhi::IDevice** outDevice,
        Slang::RefPtr<renderer_test::CoreToRHIDebugBridge>* outBridge);

    // Prints the hit/miss/eviction counters to stderr, for the test harness's exit report. To
    // stderr because test-server's stdout is the JSON-RPC transport, which stray bytes would
    // corrupt.
    static void printStats();

    static void cleanCache();
};

// RAII wrapper for cached devices to ensure proper cleanup
class CachedDeviceWrapper
{
private:
    Slang::ComPtr<rhi::IDevice> m_device;

public:
    CachedDeviceWrapper() = default;

    CachedDeviceWrapper(Slang::ComPtr<rhi::IDevice> device)
        : m_device(device)
    {
    }

    ~CachedDeviceWrapper() {}

    // Move constructor
    CachedDeviceWrapper(CachedDeviceWrapper&& other) noexcept
        : m_device(std::move(other.m_device))
    {
    }

    // Move assignment
    CachedDeviceWrapper& operator=(CachedDeviceWrapper&& other) noexcept
    {
        if (this != &other)
        {
            m_device = std::move(other.m_device);
        }
        return *this;
    }

    // Delete copy constructor and assignment
    CachedDeviceWrapper(const CachedDeviceWrapper&) = delete;
    CachedDeviceWrapper& operator=(const CachedDeviceWrapper&) = delete;

    rhi::IDevice* get() const { return m_device.get(); }
    rhi::IDevice* operator->() const { return m_device.get(); }
    operator bool() const { return m_device != nullptr; }

    Slang::ComPtr<rhi::IDevice>& getComPtr() { return m_device; }
};
