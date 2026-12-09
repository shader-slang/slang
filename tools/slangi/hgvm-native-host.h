// hgvm-native-host.h
#pragma once

#include "core/slang-basic.h"
#include "core/slang-render-api-util.h"
#include "slang-hgvm/slang-hgvm-debug-session.h"
#include "slang-hgvm/slang-hgvm.h"
#include "slangi-options.h"

#include <slang.h>

namespace SlangITool
{

/// Describes the RHI device that a native HGVM environment creates and the Slang session that
/// compiles its downstream shaders. Environments created from equal options are interchangeable,
/// so the test server runs the tests that follow each other with equal options in one environment
/// (see `TestServer::HGVMTestTool`).
struct NativeHGVMDeviceOptions
{
    Slang::RenderApiType api = Slang::RenderApiType::Unknown;
    SlangDiagnosticColor diagnosticColor = SLANG_DIAGNOSTIC_COLOR_AUTO;
    SlangOptimizationLevel shaderOptimizationLevel = SLANG_OPTIMIZATION_LEVEL_DEFAULT;
    bool reportCheckpointIntermediates = false;

    /// Enables the RHI debug layers and device validation, as render-test's
    /// `-enable-debug-layers` does. D3D12 keeps the debug-layer state per process and removes
    /// existing devices when the layer is enabled later, so every device created in one process
    /// has to follow the same setting. The test server runs render-test, the unit tests, and
    /// slangi in one process, so slang-test passes its setting to all of them.
    bool enableDebugLayers = false;

    bool operator==(const NativeHGVMDeviceOptions& other) const
    {
        return api == other.api && diagnosticColor == other.diagnosticColor &&
               shaderOptimizationLevel == other.shaderOptimizationLevel &&
               reportCheckpointIntermediates == other.reportCheckpointIntermediates &&
               enableDebugLayers == other.enableDebugLayers;
    }
};

/// Returns the device options that the slangi command line `options` selects.
inline NativeHGVMDeviceOptions getNativeHGVMDeviceOptions(const Options& options)
{
    NativeHGVMDeviceOptions deviceOptions;
    deviceOptions.api = options.api;
    deviceOptions.diagnosticColor = options.diagnosticColor;
    deviceOptions.shaderOptimizationLevel = options.shaderOptimizationLevel;
    deviceOptions.reportCheckpointIntermediates = options.reportCheckpointIntermediates;
    deviceOptions.enableDebugLayers = options.enableDebugLayers;
    return deviceOptions;
}

/// Owns the native platform, RHI device, and host services shared by sequential HGVM programs.
class NativeHGVMEnvironment : public Slang::RefObject
{
public:
    static SlangResult create(
        const NativeHGVMDeviceOptions& deviceOptions,
        Slang::RefPtr<NativeHGVMEnvironment>& outEnvironment,
        Slang::String& outError);

    ~NativeHGVMEnvironment();

    NativeHGVMEnvironment(const NativeHGVMEnvironment&) = delete;

    NativeHGVMEnvironment& operator=(const NativeHGVMEnvironment&) = delete;

    /// Waits for work submitted by the current test before its program-owned state is released.
    SlangResult waitForIdle(Slang::String& outError);

private:
    friend class NativeHGVMRuntime;

    struct Impl;
    Slang::RefPtr<Impl> m_impl;

    NativeHGVMEnvironment();
};

/// Owns one HGBC program and interpreter while borrowing a native HGVM environment.
class NativeHGVMRuntime : public Slang::RefObject
{
public:
    static SlangResult create(
        slang::IBlob* code,
        const char* programName,
        const char* workingDirectory,
        Slang::HGVM::GPUExecutionMode gpuExecution,
        Slang::HGVM::IHGVMOutputSink* outputSink,
        const NativeHGVMDeviceOptions& deviceOptions,
        Slang::RefPtr<NativeHGVMRuntime>& outRuntime,
        Slang::String& outError,
        Slang::HGVM::IEventSink* eventSink = nullptr,
        bool enableDebugging = false);

    static SlangResult create(
        NativeHGVMEnvironment* environment,
        slang::IBlob* code,
        const char* programName,
        const char* workingDirectory,
        Slang::HGVM::GPUExecutionMode gpuExecution,
        Slang::HGVM::IHGVMOutputSink* outputSink,
        Slang::RefPtr<NativeHGVMRuntime>& outRuntime,
        Slang::String& outError,
        Slang::HGVM::IEventSink* eventSink = nullptr,
        bool enableDebugging = false);

    ~NativeHGVMRuntime();

    NativeHGVMRuntime(const NativeHGVMRuntime&) = delete;

    NativeHGVMRuntime& operator=(const NativeHGVMRuntime&) = delete;

    Slang::HGVM::Program* getProgram() const;
    Slang::HGVirtualMachine* getVirtualMachine() const;
    Slang::HGVM::DebugSession* getDebugSession() const;
    void prependDebugMessages(Slang::String& ioError) const;

private:
    struct Impl;
    Slang::RefPtr<Impl> m_impl;

    NativeHGVMRuntime();
};

using DebugSessionRunner =
    SlangResult (*)(Slang::HGVM::DebugSession*, Slang::HGVM::Program*, const char*, Slang::String&);

/// Executes a compiled HGBC program using the native platform window and slang-rhi services.
SlangResult executeNativeHGBCProgram(
    slang::IBlob* code,
    const char* programName,
    const char* workingDirectory,
    const char* entryPointName,
    Slang::HGVM::GPUExecutionMode gpuExecution,
    const NativeHGVMDeviceOptions& deviceOptions,
    Slang::String& outError,
    Slang::HGVM::IEventSink* eventSink = nullptr,
    DebugSessionRunner runDebugger = nullptr,
    Slang::HGVM::IHGVMOutputSink* outputSink = nullptr);

} // namespace SlangITool
