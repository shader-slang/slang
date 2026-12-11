// We intern the bytes between brackets to exercise lookup with no terminating NUL.
// After changing the input, we check that slice and string lookups still return the original
// `Name`.

#include "compiler-core/slang-name.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(namePoolOwnsBorrowedSpelling, NoRenderApi)
{
    NamePool names;
    char input[] = {'[', 'n', 'a', 'm', 'e', ']'};
    auto name = names.getName(UnownedStringSlice(input + 1, 4));
    SLANG_CHECK_ABORT(name != nullptr);

    input[1] = 'g';
    SLANG_CHECK(name->text == UnownedStringSlice("name"));
    const char lookup[] = {'[', 'n', 'a', 'm', 'e', ']'};
    SLANG_CHECK(names.getName(UnownedStringSlice(lookup + 1, 4)) == name);
    SLANG_CHECK(names.tryGetName(String("name")) == name);
    SLANG_CHECK(names.tryGetName(String("game")) == nullptr);

    auto empty = names.getName(UnownedStringSlice());
    SLANG_CHECK(empty != nullptr);
    SLANG_CHECK(names.tryGetName(String()) == empty);
}
