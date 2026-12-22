#ifndef SLANG_LEXEME_DEFS_H
#define SLANG_LEXEME_DEFS_H

#include "core/slang-common.h"

namespace Slang
{

enum class LexemeTypeTag : uint8_t;

/// A class of lexemes identified by a contiguous range of concrete tags.
struct LexemeType
{
    /// Test whether `tag` identifies a lexeme in this class.
    constexpr bool contains(LexemeTypeTag tag) const
    {
        // We use an unsigned offset so tags below `firstTag` also produce an
        // offset outside the class's range.
        return uint32_t(tag) - uint32_t(firstTag) < tagCount;
    }

    LexemeTypeTag firstTag;
    uint8_t tagCount;
};

// clang-format off
#if 0 // FIDDLE TEMPLATE:
% local schema = require("source/compiler-core/lexeme-defs.lua")
/// A concrete lexeme kind or the sentinel for an empty lexical value.
enum class LexemeTypeTag : uint8_t
{
% for _, class in ipairs(schema.concreteClasses) do
    $(class.name),
% end
    Count,
    Unknown = Count, ///< The tag of an empty lexical value.
};

namespace LexemeTypes
{
% for _, class in ipairs(schema.classes) do
inline constexpr LexemeType $(class.name){
    LexemeTypeTag::$(schema.concreteClasses[class.firstTagIndex].name),
    $(class.tagCount)};
% end
} // namespace LexemeTypes

/// Return the diagnostic description of `tag`, or `"<unknown>"` for an empty lexeme.
inline const char* getLexemeTypeTagDescription(LexemeTypeTag tag)
{
    static constexpr const char* descriptions[] = {
% for _, class in ipairs(schema.concreteClasses) do
        $(string.format("%q", class.description)),
% end
    };
    if (tag == LexemeTypeTag::Unknown)
        return "<unknown>";
    SLANG_RELEASE_ASSERT(uint32_t(tag) < uint32_t(LexemeTypeTag::Count));
    return descriptions[uint32_t(tag)];
}
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 0
#include "compiler-core/slang-lexeme-defs.h.fiddle"
#endif // FIDDLE END
// clang-format on

} // namespace Slang

#endif // SLANG_LEXEME_DEFS_H
