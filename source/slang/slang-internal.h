#ifndef SLANG_INTERNAL_H_INCLUDED
#define SLANG_INTERNAL_H_INCLUDED

#include "slang.h"

namespace Slang
{
struct GlobalSessionInternalDesc
{
    bool isBootstrap = false;

    /// Load the builtin modules into the new global session itself, instead of sharing the
    /// frozen builtin modules of a template session (see
    /// `Session::createWithSharedBuiltinModules`).
    bool disableSharedBuiltinModules = false;
};
} // namespace Slang

SLANG_API SlangResult slang_createGlobalSessionImpl(
    const SlangGlobalSessionDesc* desc,
    const Slang::GlobalSessionInternalDesc* internalDesc,
    slang::IGlobalSession** outGlobalSession);

SLANG_API void spSetCommandLineCompilerMode(SlangCompileRequest* request);

#endif
