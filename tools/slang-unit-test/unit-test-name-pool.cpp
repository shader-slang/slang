// `NamePool` accepts counted spellings from a caller's buffer. These tests check
// that it owns the interned bytes and uses the entire spelling during lookup.

#include "compiler-core/slang-name.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(namePoolOwnsBorrowedSpelling, NoRenderApi)
{
    NamePool names;

    // The slice ends just before the closing bracket. Lookup must use the slice length.
    char input[] = {'[', 'n', 'a', 'm', 'e', ']'};
    Name* name = names.getName(UnownedStringSlice(input + 1, 4));
    SLANG_CHECK_ABORT(name != nullptr);

    // After changing the input, both lookups still find the spelling owned by the pool.
    input[1] = 'g';
    SLANG_CHECK(name->text == UnownedStringSlice("name"));
    const char lookup[] = {'[', 'n', 'a', 'm', 'e', ']'};
    SLANG_CHECK(names.getName(UnownedStringSlice(lookup + 1, 4)) == name);
    SLANG_CHECK(names.tryGetName(String("name")) == name);
    SLANG_CHECK(names.tryGetName(String("game")) == nullptr);

    Name* empty = names.getName(UnownedStringSlice());
    SLANG_CHECK(empty != nullptr);
    SLANG_CHECK(names.tryGetName(String()) == empty);
}

SLANG_UNIT_TEST(namePoolComparesCountedSpellings, NoRenderApi)
{
    NamePool names;

    // The part after the NUL belongs to the spelling because the caller supplied a length.
    const char bytes[] = {'x', '\0', 'y'};
    const UnownedStringSlice spelling(bytes, 3);
    Name* name = names.getName(spelling);
    SLANG_CHECK_ABORT(name != nullptr);
    SLANG_CHECK(name->text.getUnownedSlice() == spelling);
    SLANG_CHECK(names.getName(UnownedStringSlice(bytes, 1)) != name);
    SLANG_CHECK(names.getName(spelling) == name);
    SLANG_CHECK(names.tryGetName(String(spelling)) == name);
}
