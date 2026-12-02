#ifndef SLANG_TOKEN_TYPES_H
#define SLANG_TOKEN_TYPES_H

// `slang-token.h` includes these types in `namespace Slang` after defining `Token`.
// clang-format off
#if 0 // FIDDLE TEMPLATE:
% local schema = require("source/compiler-core/lexeme-defs.lua")
% local function tokenTypeName(class)
%     if class == schema.token then return "Token" end
%     return class.name .. "Token"
% end
% for _, class in ipairs(schema.classes) do
%     if schema.derivesFrom(class, schema.token) then
struct $(tokenTypeName(class)) : $(tokenTypeName(class.parent))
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
#include "compiler-core/slang-token-types.h.fiddle"
#endif // FIDDLE END
// clang-format on

#endif // SLANG_TOKEN_TYPES_H
