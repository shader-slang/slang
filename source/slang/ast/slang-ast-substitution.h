#pragma once

#include "core/slang-dictionary.h"
#include "core/slang-short-dictionary.h"
#include "slang-ast-support-types.h"

#include <optional>

namespace Slang
{

/// Caches the completed Val substitutions performed by one substitution operation.
///
/// Consider `struct Node<T : IModel> : IModel {}` and a type such as
/// `Node<Node<Leaf>>`. Each layer contains its inner type both as an ordinary generic argument and
/// in the declared conformance witness for `T : IModel`. Substitution follows both edges, so
/// without this cache the shared Val DAG is traversed as if it were a tree. The cache belongs to
/// the first substituteImpl dispatch on the stack and is propagated through SubstitutionSet copies.
///
/// Backed by `ShortDictionary` rather than `Dictionary` directly: most substitution operations
/// substitute through ordinary, shallow (non-shared) trees, where nearly every lookup misses and
/// the cache ends up holding only a few entries. A plain `Dictionary` pays for a heap-allocated
/// hash table on the very first `add`, even when the whole operation never revisits a single Val
/// -- pure overhead for the common case, and the root cause of #12139's front-end regression on
/// shallow generic code. `ShortDictionary` defers that allocation until an operation actually
/// substitutes through more than a handful of unique Vals, which is exactly the deeply-shared-DAG
/// case this cache exists for (see #12106 / #12100).
///
/// The `ShortDictionary` itself is only constructed by the first `add`, because most operations
/// never add an entry (see `substituteValWithCache`).
struct SubstitutionCache
{
    struct Key
    {
        // Explicit initialization lets Clang check constructibility for std::optional
        // while SubstitutionCache is still being defined.
        Key() : Key(nullptr, -1) {}
        Key(Val* val, int packExpansionIndex)
            : val(val), packExpansionIndex(packExpansionIndex)
        {
        }

        Val* val;
        int packExpansionIndex;

        bool operator==(const Key& other) const
        {
            return val == other.val && packExpansionIndex == other.packExpansionIndex;
        }

        HashCode getHashCode() const
        {
            return combineHash(Slang::getHashCode(val), Slang::getHashCode(packExpansionIndex));
        }
    };

    struct Result
    {
        Result() : Result(nullptr, 0) {}
        Result(Val* val, int diff) : val(val), diff(diff) {}

        Val* val;
        int diff;
    };

    SubstitutionCache(ASTBuilder* astBuilder, DeclRefBase* substitutionDeclRef)
        : m_astBuilder(astBuilder), m_substitutionDeclRef(substitutionDeclRef)
    {
    }

    void validateContext(ASTBuilder* astBuilder, const SubstitutionSet& subst) const
    {
        SLANG_ASSERT(astBuilder == m_astBuilder);
        SLANG_ASSERT(subst.declRef == m_substitutionDeclRef);
        SLANG_ASSERT(subst.substitutionCache == this);
    }

    const Result* tryGet(const Key& key) const
    {
        return m_entries ? m_entries->tryGetValue(key) : nullptr;
    }

    void add(const Key& key, const Result& result)
    {
        if (!m_entries)
            m_entries.emplace();
        m_entries->add(key, result);
    }

private:
    ASTBuilder* m_astBuilder = nullptr;
    DeclRefBase* m_substitutionDeclRef = nullptr;
    std::optional<ShortDictionary<Key, Result>> m_entries;
};

/// Dispatches a Val substitution through the operation-local cache.
///
/// Entries are added only after dispatch returns, so recursive cycles retain their existing
/// behavior. The saved diff is a delta because substituteImpl is specified to increment ioDiff.
///
/// A Val without Val operands is a leaf of the shared Val DAG the cache exists for. Leaves are
/// cheap to substitute and almost never revisited within one operation (when compiling
/// Falcor2's render module, 4.8K hits out of 1.8M leaf lookups), so they bypass the cache, and
/// an operation that starts at a leaf does not create one.
///
/// The Val an operation starts at is dispatched without a cache lookup or entry: a Val cannot
/// contain itself, so the operation cannot reach it again.
template<typename TDispatcher>
Val* substituteValWithCache(
    Val* val,
    ASTBuilder* astBuilder,
    SubstitutionSet subst,
    int* ioDiff,
    const TDispatcher& dispatcher)
{
    if (!val->hasValOperands())
    {
        int diff = 0;
        auto result = dispatcher(subst, &diff);
        *ioDiff += diff;
        return result;
    }

    if (!subst.substitutionCache)
    {
        SubstitutionCache cache(astBuilder, subst.declRef);
        subst.substitutionCache = &cache;
        int diff = 0;
        auto result = dispatcher(subst, &diff);
        *ioDiff += diff;
        return result;
    }

    auto cache = subst.substitutionCache;
    cache->validateContext(astBuilder, subst);

    SubstitutionCache::Key key = {val, subst.packExpansionIndex};
    if (auto cachedResult = cache->tryGet(key))
    {
        *ioDiff += cachedResult->diff;
        return cachedResult->val;
    }

    int diff = 0;
    auto result = dispatcher(subst, &diff);
    cache->add(key, {result, diff});
    *ioDiff += diff;
    return result;
}

} // namespace Slang
