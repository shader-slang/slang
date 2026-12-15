// slang-name.h
#ifndef SLANG_NAME_H_INCLUDED
#define SLANG_NAME_H_INCLUDED

// This file defines the `Name` type, used to represent
// the name of types, variables, etc. in the AST.

#include "core/slang-basic.h"

namespace Slang
{

// The `Name` type is used to represent the name of a type, variable, etc.
//
// The key benefit of using `Name`s instead of raw strings is that `Name`s
// can be compared for equality just by testing pointer equality. Names
// also don't require any memory management; you can just retain an ordinary
// pointer to one and not deal with reference-counting overhead.
//
// In order to provide these benefits, a `Name` can only be created using
// a `NamePool` that owns the allocations for all the names (so they get
// cleaned up when the pool is deleted), and which is responsible for
// ensuring the uniqueness of name objects.
//
class Name : public RefObject
{
public:
    // The raw text of the name.
    //
    // Note that at some point in the future we might have other categories
    // of name than "simple" names, and so this might change to a structured
    // ADT instead of a simple string.
    String text;
};

// Get the textual string representation of a name
// (e.g., so that it can be printed).
String getText(Name* name);

/// Get the text as unowned string slice
UnownedStringSlice getUnownedStringSliceText(Name* name);

// Get a name as a C style string, or nullptr if name is nullptr
const char* getCstr(Name* name);

// A `NamePool` is used to store and look up names.
// If two systems need to work together with names, and be sure that they
// get equivalent names for a string like `"Foo"`, then they need to use
// the same name pool (directly or indirectly).
//
struct NamePool
{
    // Find or create the `Name` that represents the given `text`.
    Name* getName(UnownedStringSlice text);
    Name* getName(String const& text);
    // Try find the `Name` that represents the given `text`.
    // If the name does not exist, return nullptr
    Name* tryGetName(String const& text);

private:
    // The hash and comparison both opt in to lookup by slice. `Dictionary` can then
    // search for a spelling without constructing the `String` used for a stored key.

    /// Hashes a name spelling identically in a `String` or `UnownedStringSlice`.
    struct NameTextHash : Hash<String>
    {
        using is_transparent = void;
        using Hash<String>::operator();
        HashCode operator()(UnownedStringSlice text) const { return text.getHashCode(); }
    };

    /// Compares name spellings by length and byte contents.
    ///
    /// For a borrowed lookup, `Dictionary` passes the slice first and the stored key second.
    struct NameTextEqual
    {
        using is_transparent = void;

        bool operator()(const String& left, const String& right) const
        {
            return left.getUnownedSlice() == right.getUnownedSlice();
        }

        bool operator()(UnownedStringSlice spelling, const String& storedKey) const
        {
            return spelling == storedKey.getUnownedSlice();
        }
    };

    // The dictionary owns the key bytes for each interned name.
    Dictionary<String, RefPtr<Name>, NameTextHash, NameTextEqual> names;
};

} // namespace Slang

#endif
