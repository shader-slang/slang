// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <cstdint>
#include <memory>
#include <slang-rhi.h>

namespace Slang::HGVM
{
/// Share one Vulkan surface with a Windows compositor. The caller must duplicate
/// the NT handles before retiring the pool and release each slot before reusing it.
class SharedTexturePool
{
public:
    static constexpr unsigned kCount = 3;

    SharedTexturePool();
    ~SharedTexturePool();

    bool initialize(rhi::IDevice* device, const rhi::TextureDesc& desc);
    /// Borrow a render target until release. After a rejected present, acquiring
    /// the same slot preserves its contents for readTexture. Drop all texture and
    /// view references before destroying or reinitializing the pool.
    rhi::ITexture* acquire(unsigned slot);
    /// Submit after rendering. Returns true once the external reader can sample.
    bool release(unsigned slot);
    uint32_t handle(unsigned slot) const;
    uint32_t vendor() const;
    uint32_t deviceId() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace Slang::HGVM
