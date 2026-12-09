// slang-token.h
#ifndef SLANG_TOKEN_H_INCLUDED
#define SLANG_TOKEN_H_INCLUDED

#include "core/slang-basic.h"
#include "slang-name.h"
#include "slang-source-loc.h"

namespace Slang
{

class Name;

enum class TokenType : uint8_t
{
#define TOKEN(NAME, DESC) NAME,
#include "slang-token-defs.h"
};

char const* TokenTypeToString(TokenType type);

typedef uint8_t TokenFlags;
struct TokenFlag
{
    enum Enum : TokenFlags
    {
        AtStartOfLine = 1 << 0,
        AfterWhitespace = 1 << 1,
        ScrubbingNeeded = 1 << 2,
        Name = 1 << 3, ///< The token stores its spelling in an interned name.
    };
};

class Token
{
public:
    TokenType getTypeTag() const { return m_type; }
    TokenFlags getFlags() const { return m_flags; }
    SourceLoc getLoc() const { return m_loc; }

    void setTypeTag(TokenType type) { m_type = type; }
    void setFlags(TokenFlags flags) { m_flags = flags; }
    void setLoc(SourceLoc loc) { m_loc = loc; }

    bool hasContent() const { return m_charsCount > 0; }
    /// The length of the logical spelling in bytes.
    Index getLogicalSpellingLength() const { return m_charsCount; }

    /// The borrowed spelling with escaped newlines removed by the lexer.
    UnownedStringSlice getLogicalSpelling() const;
    void setLogicalSpelling(const UnownedStringSlice& content);

    Name* getName() const;

    Name* getNameOrNull() const;

    SLANG_FORCE_INLINE void setName(Name* inName);

    Token() { m_charsNameUnion.chars = nullptr; }

    Token(
        TokenType inType,
        const UnownedStringSlice& inContent,
        SourceLoc inLoc,
        TokenFlags inFlags = 0)
        : m_flags(inFlags)
    {
        SLANG_ASSERT((inFlags & TokenFlag::Name) == 0);
        m_type = inType;
        m_charsNameUnion.chars = inContent.begin();
        m_charsCount = uint32_t(inContent.getLength());
        m_loc = inLoc;
    }
    Token(TokenType inType, Name* name, SourceLoc inLoc, TokenFlags inFlags = 0)
    {
        SLANG_ASSERT(name);
        m_type = inType;
        m_flags = inFlags | TokenFlag::Name;
        m_charsNameUnion.name = name;
        m_charsCount = uint32_t(name->text.getLength());
        m_loc = inLoc;
    }

private:
    TokenType m_type = TokenType::Unknown;
    TokenFlags m_flags = 0;

    SourceLoc m_loc;
    uint32_t m_charsCount = 0;

    union CharsNameUnion
    {
        const char* chars;
        Name* name;
    };

    CharsNameUnion m_charsNameUnion;
};

/// An atomic lexeme uses the same storage as a token until trivia is attached to tokens.
using Lexeme = Token;

// ---------------------------------------------------------------------------
SLANG_FORCE_INLINE UnownedStringSlice Token::getLogicalSpelling() const
{
    return (m_flags & TokenFlag::Name) ? m_charsNameUnion.name->text.getUnownedSlice()
                                       : UnownedStringSlice(m_charsNameUnion.chars, m_charsCount);
}

// ---------------------------------------------------------------------------
SLANG_FORCE_INLINE Name* Token::getName() const
{
    return getNameOrNull();
}

// ---------------------------------------------------------------------------
SLANG_FORCE_INLINE Name* Token::getNameOrNull() const
{
    return (m_flags & TokenFlag::Name) ? m_charsNameUnion.name : nullptr;
}

// ---------------------------------------------------------------------------
SLANG_FORCE_INLINE void Token::setLogicalSpelling(const UnownedStringSlice& content)
{
    m_flags &= ~TokenFlag::Name;
    m_charsNameUnion.chars = content.begin();
    m_charsCount = uint32_t(content.getLength());
}

// ---------------------------------------------------------------------------
SLANG_FORCE_INLINE void Token::setName(Name* inName)
{
    SLANG_ASSERT(inName);
    m_flags |= TokenFlag::Name;
    m_charsNameUnion.name = inName;
    m_charsCount = uint32_t(inName->text.getLength());
}


} // namespace Slang

#endif
