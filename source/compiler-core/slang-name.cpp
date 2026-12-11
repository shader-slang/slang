// slang-name.cpp
#include "slang-name.h"

namespace Slang
{

String getText(Name* name)
{
    if (!name)
        return String();
    return name->text;
}

UnownedStringSlice getUnownedStringSliceText(Name* name)
{
    return name ? name->text.getUnownedSlice() : UnownedStringSlice();
}

const char* getCstr(Name* name)
{
    return name ? name->text.getBuffer() : nullptr;
}

Name* NamePool::getName(UnownedStringSlice text)
{
    if (m_frozenBasePool)
    {
        if (auto name = m_frozenBasePool->_findFrozenName(text))
            return name;
    }
    if (m_frozenState)
        return _getNameInFrozenPool(text, true);

    if (auto found = names.tryGetValue(text))
        return *found;

    RefPtr<Name> name = new Name();
    name->text = text;
    names.add(text, name);
    return name;
}

Name* NamePool::getName(String const& text)
{
    return getName(text.getUnownedSlice());
}

Name* NamePool::tryGetName(String const& text)
{
    if (m_frozenBasePool)
    {
        if (auto name = m_frozenBasePool->_findFrozenName(text.getUnownedSlice()))
            return name;
    }
    if (m_frozenState)
        return _getNameInFrozenPool(text.getUnownedSlice(), false);

    if (auto found = names.tryGetValue(text))
        return *found;
    return nullptr;
}

void NamePool::freeze()
{
    SLANG_ASSERT(!m_frozenState);
    SLANG_ASSERT(!m_frozenBasePool);
    m_frozenState = std::make_unique<FrozenState>();
}

void NamePool::setFrozenBasePool(NamePool* basePool)
{
    SLANG_RELEASE_ASSERT(basePool && basePool->isFrozen());
    SLANG_ASSERT(names.getCount() == 0);
    m_frozenBasePool = basePool;
}

Name* NamePool::_findFrozenName(UnownedStringSlice text) const
{
    SLANG_ASSERT(m_frozenState);
    if (auto found = names.tryGetValue(text))
        return *found;
    return nullptr;
}

Name* NamePool::_getNameInFrozenPool(UnownedStringSlice text, bool createIfMissing)
{
    if (auto name = _findFrozenName(text))
        return name;

    std::lock_guard<std::mutex> lock(m_frozenState->mutex);
    auto& addedNames = m_frozenState->namesAddedAfterFreeze;
    if (auto found = addedNames.tryGetValue(text))
        return *found;
    if (!createIfMissing)
        return nullptr;

    // Code that runs on behalf of a global session should create its names through the
    // session's own pool. A name created here is distinct from any `Name` with the same text in
    // a session pool layered on this one, so reaching this point indicates a path that uses the
    // shared builtin AST builder where it should use a session-specific one.
    SLANG_ASSERT_FAILURE("name created in a frozen name pool");

    RefPtr<Name> name = new Name();
    name->text = text;
    addedNames.add(text, name);
    return name;
}

} // namespace Slang
