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
    // We may see the same identifier many times while lexing a file.
    // We look up the borrowed slice first and allocate a `Name` and its
    // spelling only when the spelling first appears in this pool.
    auto& names = m_storage->names;
    RefPtr<Name> name;
    if (names.tryGetValue(text, name))
        return name;

    name = new Name();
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
    RefPtr<Name> name;
    if (m_storage->names.tryGetValue(text, name))
        return name;
    return nullptr;
}

} // namespace Slang
