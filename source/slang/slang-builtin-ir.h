#pragma once

#include "slang/ir/slang-ir.h"

#include <shared_mutex>

namespace Slang
{

/// One serialized builtin library. Definitions keep their identity for the
/// life of the session. Adding globals also adds uses to existing operands,
/// so readers must finish traversing the IR before a writer can extend it.
struct BuiltinIR : RefObject
{
    using ReadLock = std::shared_lock<std::shared_mutex>;

    /// Append all matches for name, leaving symbols unchanged on a miss.
    /// Borrowed symbols keep their addresses between lowering and prelink.
    /// Hold the returned lock while inspecting them, then reacquire a read lock
    /// for the clone pass. Never hold a read lock across another load.
    [[nodiscard]] virtual ReadLock findSymbols(UnownedStringSlice name, List<IRInst*>& symbols) = 0;
    [[nodiscard]] ReadLock lockForRead() { return ReadLock(m_mutex); }

    /// Load definitions needed by inputs into the same, possibly partial, outModule.
    /// includeAnnotations follows reverse annotation edges. Later requests accumulate
    /// definitions and never discard annotations loaded by earlier requests.
    /// Inputs follow the linker cache contract: invalidate linking info if
    /// module-scope linkage changes. The linker clones under the returned lock.
    [[nodiscard]] virtual ReadLock loadForLink(
        ArrayView<IRModule*> inputs,
        bool includeAnnotations,
        IRModule*& outModule) = 0;

    virtual bool isFullyLoaded() = 0;

    /// Complete the same module before exposing it through Module::getIRModule().
    virtual IRModule* getFullModule() = 0;

protected:
    std::shared_mutex m_mutex;
};

} // namespace Slang
