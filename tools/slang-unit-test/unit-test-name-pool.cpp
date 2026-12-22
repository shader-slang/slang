// A lexer can look up a name using a slice of a larger buffer. The dictionary's
// transparent lookup policies avoid copying the slice during lookup. The tests
// check which names the lookup returns and who owns their spelling bytes.

#include "compiler-core/slang-name.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(namePoolOwnsBorrowedSpelling, NoRenderApi)
{
    NamePool names;

    // Only `name` belongs to the spelling, even though the buffer continues with `]`.
    char input[] = {'[', 'n', 'a', 'm', 'e', ']'};
    Name* name = names.getName(UnownedStringSlice(input + 1, 4));
    SLANG_CHECK_ABORT(name != nullptr);

    // We overwrite the caller's buffer after interning the name. A later
    // lookup of the original spelling should return the same `Name`.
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

    // The length includes the NUL and the byte after it. The pool must
    // distinguish the full spelling from the one-byte name `x`.
    const char bytes[] = {'x', '\0', 'y'};
    const UnownedStringSlice spelling(bytes, 3);
    Name* name = names.getName(spelling);
    SLANG_CHECK_ABORT(name != nullptr);
    SLANG_CHECK(name->text.getUnownedSlice() == spelling);
    SLANG_CHECK(names.getName(UnownedStringSlice(bytes, 1)) != name);
    SLANG_CHECK(names.getName(spelling) == name);
    SLANG_CHECK(names.tryGetName(String(spelling)) == name);
}
