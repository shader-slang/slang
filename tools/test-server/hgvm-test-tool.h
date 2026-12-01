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

private:
    struct Impl;
    Slang::RefPtr<Impl> m_impl;
};

} // namespace TestServer
