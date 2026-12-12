#ifndef SLANG_RAW_LEXEME_TYPES_H
#define SLANG_RAW_LEXEME_TYPES_H

// `slang-token.h` includes these types in `namespace Slang` after defining `Lexeme`.
// clang-format off
#if 0 // FIDDLE TEMPLATE:
% local schema = require("source/compiler-core/lexeme-defs.lua")
% local function rawTypeName(class)
%     if class == schema.root or class == schema.trivia then
%         return class.name
%     elseif schema.derivesFrom(class, schema.trivia) then
%         return class.name .. "Trivia"
%     else
%         return "Raw" .. class.name
%     end
% end
% for _, class in ipairs(schema.classes) do
%     if class ~= schema.root then
struct $(rawTypeName(class)) : $(rawTypeName(class.parent))
{
    static constexpr LexemeType type = LexemeTypes::$(class.name);
%         if not class.isAbstract then
    static constexpr LexemeTypeTag tag = LexemeTypeTag::$(class.name);
%         end
};

%     end
% end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 0
#include "compiler-core/slang-raw-lexeme-types.h.fiddle"
#endif // FIDDLE END
// clang-format on

#endif // SLANG_RAW_LEXEME_TYPES_H
