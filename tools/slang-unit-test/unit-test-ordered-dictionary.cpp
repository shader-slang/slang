// After removing an entry, we force several rehashes and check that the first
// value stays at the same address. We also verify insertion order and values.

#include "core/slang-basic.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(orderedDictionaryGrowth, NoRenderApi)
{
    OrderedDictionary<int, int> dict;
    dict.add(0, 0);
    auto first = dict.tryGetValue(0);
    SLANG_CHECK_ABORT(first);

    // Removing key 1 leaves a gap in the sequence we expect during iteration.
    dict.add(1, 1);
    dict.remove(1);
    for (int i = 2; i < 300; ++i)
        dict.add(i, i * 2);
    SLANG_CHECK(dict.tryGetValue(0) == first);
    SLANG_CHECK(!dict.containsKey(1));

    int expected = 0;
    for (auto& pair : dict)
    {
        SLANG_CHECK(pair.key == expected);
        auto value = dict.tryGetValue(expected);
        SLANG_CHECK_ABORT(value);
        SLANG_CHECK(*value == expected * 2);
        expected += expected == 0 ? 2 : 1;
    }
    SLANG_CHECK(expected == 300);
    dict.clear();
    dict.add(1, 2);
    SLANG_CHECK(dict.containsKey(1));
    SLANG_CHECK(!dict.containsKey(0));
}
