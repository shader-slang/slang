// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include "core/slang-basic.h"
#include "core/slang-std-writers.h"
#include "slangi-options.h"


namespace slang
{
struct IGlobalSession;
}

namespace TestServer
{

/// Compiles and executes HGVM tests while retaining compiler sessions and the native RHI host.
///
/// The tool keeps the native environment of the most recent test, so that the tests that follow
/// with the same device options run on the same RHI device. It keeps one environment only: each
/// environment owns a device, and the driver has a small pool of resources that all the devices
/// of the machine share. Consider a file that runs one program with `-api d3d12`, `-api vulkan`
/// and `-api cuda`: if the tool kept an environment for each of them, every test server would
/// hold three devices until it exits, and device creation would start to fail in the servers
/// that run next to it.
class HGVMTestTool : public Slang::RefObject
{
public:
    HGVMTestTool();
    ~HGVMTestTool() override;
    HGVMTestTool(const HGVMTestTool&) = delete;
    HGVMTestTool& operator=(const HGVMTestTool&) = delete;

    SlangResult execute(
        Slang::StdWriters* stdWriters,
        slang::IGlobalSession* globalSession,
        const SlangITool::Options& options);

    /// Releases the native environment that the tool keeps between tests, and with it the RHI
    /// device of that environment. The test server calls this before it runs a request that can
    /// create devices of its own, so that the device of HGVM does not use the resources of the
    /// driver while those devices exist. The next HGVM test creates a new environment.
    void releaseEnvironment();

private:
    struct Impl;
    Slang::RefPtr<Impl> m_impl;
};

} // namespace TestServer
