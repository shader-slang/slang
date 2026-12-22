// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <node_api.h>
#include <slang.h>

namespace Slang::HGVM::Node
{
// This tag identifies the layout below across independently built Node-API addons.
// A change to the layout requires a new tag and moduleReflectionVersion.
constexpr napi_type_tag kModuleReflectionV1 = {0x31e3209a76894531, 0x961ed47a8e0eacd7};

struct ModuleReflection
{
    slang::IModule* module;
    // Null when the caller loaded all exports without selecting a host entry.
    slang::IEntryPoint* entryPoint;
};

/// Borrow the checked declarations only during the synchronous vm.load callback.
/// The caller must use the same Slang library on the VM thread. Do not retain
/// this view or pointers obtained through it after the callback returns.
inline const ModuleReflection* getModuleReflection(napi_env env, napi_value value)
{
    bool matches = false;
    void* data = nullptr;
    if (napi_check_object_type_tag(env, value, &kModuleReflectionV1, &matches) != napi_ok ||
        !matches || napi_unwrap(env, value, &data) != napi_ok)
        return nullptr;
    auto view = static_cast<const ModuleReflection*>(data);
    return view && view->module ? view : nullptr;
}
} // namespace Slang::HGVM::Node
