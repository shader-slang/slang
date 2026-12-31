#pragma once

#include "core/slang-short-list.h"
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

    /// Borrowed symbols keep their addresses between lowering and prelink.
    /// Hold the returned lock while inspecting them, then reacquire a read lock
    /// for the clone pass. Never hold a read lock across another load.
    [[nodiscard]] virtual ReadLock findSymbols(UnownedStringSlice name, List<IRInst*>& symbols) = 0;
    [[nodiscard]] ReadLock lockForRead() { return ReadLock(m_mutex); }

    /// Inputs follow the linker cache contract: invalidate linking info if
    /// module-scope linkage changes. The linker clones under the returned lock.
    [[nodiscard]] virtual ReadLock loadForLink(
        ArrayView<IRModule*> inputs,
        bool includeAnnotations,
        IRModule*& outModule,
        ConstArrayView<RefPtr<ModuleLinkingInfo>> peers = {}) = 0;

    virtual bool isFullyLoaded() = 0;

    /// Complete the same module before exposing it through Module::getIRModule().
    virtual IRModule* getFullModule() = 0;

    /// True only when the archive can confirm that no globals have been decoded.
    virtual bool isUnloaded() { return false; }

    /// Indexed archives can answer this query without materializing the definition.
    virtual bool containsSymbol(UnownedStringSlice name)
    {
        List<IRInst*> matches;
        auto read = findSymbols(name, matches);
        return matches.getCount() != 0;
    }

protected:
    std::shared_mutex m_mutex;
};

/// Resolves serialized libraries before linking and keeps the selected IR
/// stable during cloning. Positions count the ordinary modules before a library.
struct BuiltinIRLink
{
    /// Borrow each library once, in nondecreasing order of ordinary-module position.
    /// Repeated registrations keep the first position.
    void add(BuiltinIR* library, Index position);

    /// Insert the selected modules into the ordinary module list and hold their
    /// read locks until release() or destruction. Call once before cloning.
    void load(List<IRModule*>& modules, bool includeAnnotations);

    /// Drop the read locks after cloning. Registered libraries remain in the list.
    void release();

private:
    // The insertion position includes the preceding libraries as well as ordinary modules.
    struct Entry
    {
        BuiltinIR* library;
        Index position;
        IRModule* module = nullptr;
    };
    ShortList<Entry, 2> m_entries;
    BuiltinIR::ReadLock m_singleLock;
    List<BuiltinIR::ReadLock> m_locks;
};

} // namespace Slang
