#pragma once

#include "slang-support.h"

#include <mutex>
#include <slang-rhi.h>
#include <string>
#include <unordered_map>
#include <vector>

// Device Cache for preventing NVIDIA Tegra driver state corruption
// This cache reuses Vulkan instances and devices to avoid the VK_ERROR_INCOMPATIBLE_DRIVER
// issue that occurs after ~19 device creation/destruction cycles on Tegra platforms.
// Uses ComPtr for automatic device lifecycle management - devices are released when removed from
// cache.
class DeviceCache
{
public:
    // The key holds only the inputs that change the device itself. The profile, the target flags
    // and the default matrix layout are not here: they only configure the Slang session that the
    // device owns, and render-test compiles each test shader in its own session. The caller
    // checks the shader model of the test against the features of the device (see
    // render-test-main.cpp). `makeKey` sets the fields that do not apply to the API to a fixed
    // value, so that two descriptions of the same device give one key.
    struct DeviceCacheKey
    {
        rhi::DeviceType deviceType;
        bool enableValidation;
        bool enableRayTracingValidation;

        // Only D3D11 and D3D12 read the NVAPI slot.
        uint32_t nvapiExtUavSlot;

        // Only D3D12 uses the experimental features.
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

    struct CachedDevice
    {
        Slang::ComPtr<rhi::IDevice> device;

        // The bridge this device was created with (as desc.debugCallback); a cached device cannot
        // be re-pointed, so acquireDevice returns this exact bridge on reuse (see #11856).
        Slang::RefPtr<renderer_test::CoreToRHIDebugBridge> bridge;

        // The value of the use counter when `acquireDevice` last returned this device. The
        // cache evicts the device with the lowest value (least recently used).
        uint64_t lastUseOrder;

        CachedDevice();
    };

public:
    // Returns the key of `desc`. A field that does not apply to the API of `desc` has a fixed
    // value.
    static DeviceCacheKey makeKey(const rhi::DeviceDesc& desc);

    // Counters that tell how well the cache works. When the environment variable
    // SLANG_TEST_DEVICE_CACHE_STATS is set, `cleanCache` prints them to the standard error.
    struct Stats
    {
        uint64_t hits = 0;
        uint64_t misses = 0;
        uint64_t evictions = 0;
        uint64_t peakDevices = 0;
    };

private:
    static constexpr int MAX_CACHED_DEVICES = 10;

    // Use function-local statics to control destruction order (Meyer's singleton pattern)
    static std::mutex& getMutex();
    static std::unordered_map<DeviceCacheKey, CachedDevice, DeviceCacheKeyHash>& getDeviceCache();
    static uint64_t& getNextUseOrder();
    static Stats& getStats();
    static std::string& getGroup();

    // Evicts least recently used devices until the cache has room for `reserve` more devices.
    static void evictToFit(int reserve);

public:
    // Acquires or reuses a device for `desc` and returns the bridge it is wired to via `outBridge`
    // (both out-params required). A reused device returns its original bridge, so the caller can
    // bind to the bridge the device actually uses (see #11856).
    static SlangResult acquireDevice(
        const rhi::DeviceDesc& desc,
        rhi::IDevice** outDevice,
        Slang::RefPtr<renderer_test::CoreToRHIDebugBridge>* outBridge);

    // Tells the cache which group of devices the next tests use. When the group differs from the
    // group of the previous call, the cache releases all its devices first. A caller that runs the
    // tests sorted by device passes the same group for the tests of one device, so a process holds
    // the devices of one group only. An empty group does nothing.
    static void enterGroup(const char* group);

    // Releases the cached devices of `deviceType`. A test that runs without the cache calls this
    // before it creates its own device. Some APIs give one device for each adapter in a process:
    // D3D12CreateDevice returns the device that exists already. If a cached device stayed alive,
    // the device of the test would be the cached device, and the memory that the test makes the
    // driver hold (such as the large stacks of tests/bugs/stk-chk.slang) would stay until the
    // cache releases that device.
    static void releaseDevicesOfType(rhi::DeviceType deviceType);

    // Releases `device` when the cache holds it. A test that fails on a device calls this, because
    // the failure can leave the device unusable for the tests that follow.
    static void releaseDevice(rhi::IDevice* device);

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
