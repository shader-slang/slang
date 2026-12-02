// slang-token.h
#ifndef SLANG_TOKEN_H_INCLUDED
#define SLANG_TOKEN_H_INCLUDED

#include "core/slang-array-view.h"
#include "core/slang-basic.h"
#include "slang-lexeme-defs.h"
#include "slang-name.h"
#include "slang-source-loc.h"

#include <type_traits>

namespace Slang
{

using TokenType = LexemeTypeTag;
char const* TokenTypeToString(TokenType type);

using TokenFlags = uint8_t;

/// The logical whitespace context of a lexical occurrence.
struct TokenFlag
{
    enum Enum : TokenFlags
    {
        AtStartOfLine = 1 << 0,
        AfterWhitespace = 1 << 1,
    };
};

class TokenPool;
class TriviaList;

/// A lexeme's shared kind, physical and logical spellings, and optional name.
class LexemeObj
{
public:
    LexemeTypeTag getTypeTag() const { return m_kind; }
    UnownedStringSlice getPhysicalSpelling() const { return m_physicalSpelling; }
    UnownedStringSlice getLogicalSpelling() const { return m_logicalSpelling; }
    Name* getNameOrNull() const { return m_name; }

private:
    friend class TokenPool;
    friend struct Lexeme;
    friend struct Token;

    LexemeObj(
        TokenPool* pool,
        LexemeTypeTag kind,
        UnownedStringSlice physicalSpelling,
        UnownedStringSlice logicalSpelling,
        Name* name)
        : m_pool(pool)
        , m_physicalSpelling(physicalSpelling)
        , m_logicalSpelling(logicalSpelling)
        , m_name(name)
        , m_kind(kind)
    {
    }

    TokenPool* m_pool;
    UnownedStringSlice m_physicalSpelling;
    UnownedStringSlice m_logicalSpelling;
    Name* m_name;
    LexemeTypeTag m_kind;
};

/// One occurrence of a raw token or trivia.
///
/// The default value is empty and tests as false. EOF is a non-empty occurrence.
/// Spellings and names remain available while the originating pool is alive.
struct Lexeme
{
    static constexpr LexemeType type = LexemeTypes::Lexeme;

    explicit operator bool() const { return m_object != nullptr; }
    const LexemeObj* getObject() const { return m_object; }
    SourceLoc getLoc() const { return m_loc; }
    TokenFlags getFlags() const { return m_flags; }
    TokenPool* getPool() const { return m_object ? m_object->m_pool : nullptr; }
    LexemeTypeTag getTypeTag() const
    {
        return m_object ? m_object->getTypeTag() : LexemeTypeTag::Unknown;
    }

    /// The bytes consumed by the lexer, or the spelling supplied for a synthesized lexeme.
    UnownedStringSlice getPhysicalSpelling() const
    {
        return m_object ? m_object->getPhysicalSpelling() : UnownedStringSlice();
    }

    /// The spelling after escaped newlines have been removed from lexed input.
    UnownedStringSlice getLogicalSpelling() const
    {
        return m_object ? m_object->getLogicalSpelling() : UnownedStringSlice();
    }

    Index getPhysicalSpellingLength() const { return getPhysicalSpelling().getLength(); }
    Index getLogicalSpellingLength() const { return getLogicalSpelling().getLength(); }
    bool hasLogicalSpelling() const { return getLogicalSpellingLength() != 0; }
    Name* getNameOrNull() const { return m_object ? m_object->getNameOrNull() : nullptr; }
    Name* getName() const { return getNameOrNull(); }
    /// The physical spelling's location and the location immediately after its bytes.
    SourceRange getSpellingRange() const
    {
        return m_loc.isValid() ? SourceRange(m_loc, m_loc + getPhysicalSpellingLength())
                               : SourceRange();
    }

    template<typename T>
    bool is() const
    {
        static_assert(std::is_base_of_v<Lexeme, T>);
        return T::type.contains(getTypeTag());
    }

    /// Returns the occurrence as `T` if its kind matches, or an empty `T`.
    template<typename T>
    T as() const
    {
        T result;
        if (is<T>())
            static_cast<Lexeme&>(result) = *this;
        return result;
    }

private:
    friend class TokenPool;
    friend class TriviaList;
    friend struct Token;

    const LexemeObj* m_object = nullptr;
    SourceLoc m_loc;
    TokenFlags m_flags = 0;
};

#include "slang-raw-lexeme-types.h"

/// The raw token and its ordered trivia shared by token occurrences.
class TokenObj
{
private:
    friend class TokenPool;
    friend struct Token;

    TokenObj(
        const LexemeObj* raw,
        ConstArrayView<const LexemeObj*> leading,
        ConstArrayView<const LexemeObj*> trailing,
        Index leadingLength)
        : m_raw(raw), m_leading(leading), m_trailing(trailing), m_leadingLength(leadingLength)
    {
    }

    const LexemeObj* m_raw;
    ConstArrayView<const LexemeObj*> m_leading;
    ConstArrayView<const LexemeObj*> m_trailing;
    Index m_leadingLength;
};

/// A raw token occurrence with its leading and trailing trivia.
///
/// The default value is empty and tests as false. EOF is a non-empty token and
/// can have leading trivia. The location and spellings refer to the raw token.
/// The flags describe logical whitespace, which may change during preprocessing
/// independently of the physical trivia.
struct Token
{
    static constexpr LexemeType type = LexemeTypes::Token;

    explicit operator bool() const { return m_object != nullptr; }
    const TokenObj* getObject() const { return m_object; }
    SourceLoc getLoc() const { return m_loc; }
    TokenFlags getFlags() const { return m_flags; }
    TokenPool* getPool() const { return m_object ? m_object->m_raw->m_pool : nullptr; }
    TokenType getTypeTag() const
    {
        return m_object ? m_object->m_raw->getTypeTag() : TokenType::Unknown;
    }
    UnownedStringSlice getPhysicalSpelling() const
    {
        return m_object ? m_object->m_raw->getPhysicalSpelling() : UnownedStringSlice();
    }
    UnownedStringSlice getLogicalSpelling() const
    {
        return m_object ? m_object->m_raw->getLogicalSpelling() : UnownedStringSlice();
    }
    Index getPhysicalSpellingLength() const { return getPhysicalSpelling().getLength(); }
    Index getLogicalSpellingLength() const { return getLogicalSpelling().getLength(); }
    bool hasLogicalSpelling() const { return getLogicalSpellingLength() != 0; }
    Name* getNameOrNull() const { return m_object ? m_object->m_raw->getNameOrNull() : nullptr; }
    Name* getName() const { return getNameOrNull(); }
    /// The physical spelling's location and the location immediately after its bytes.
    SourceRange getSpellingRange() const { return getRawToken().getSpellingRange(); }
    RawToken getRawToken() const;
    TriviaList getLeadingTrivia() const;
    TriviaList getTrailingTrivia() const;

    /// Returns the same occurrence with the supplied logical whitespace flags.
    Token withFlags(TokenFlags flags) const
    {
        auto token = *this;
        token.m_flags = flags;
        return token;
    }

    template<typename T>
    bool is() const
    {
        static_assert(std::is_base_of_v<Token, T>);
        return T::type.contains(getTypeTag());
    }

    /// Returns the occurrence as `T` if its kind matches, or an empty `T`.
    template<typename T>
    T as() const
    {
        T result;
        if (is<T>())
            static_cast<Token&>(result) = *this;
        return result;
    }

private:
    friend class TokenPool;

    const TokenObj* m_object = nullptr;
    SourceLoc m_loc;
    TokenFlags m_flags = 0;
};

#include "slang-token-types.h"

/// A sequence of trivia adjacent to a token in the input.
///
/// Iteration yields individual occurrences in input order. Their locations are
/// offsets from the raw token's location, or invalid if that location is invalid.
/// Each returned `Trivia` has zero occurrence flags.
class TriviaList
{
public:
    struct Iterator
    {
        Trivia operator*() const { return makeTrivia(*cursor, loc); }
        Iterator& operator++()
        {
            if (loc.isValid())
                loc = loc + (*cursor)->getPhysicalSpelling().getLength();
            ++cursor;
            return *this;
        }
        bool operator!=(const Iterator& other) const { return cursor != other.cursor; }

        const LexemeObj* const* cursor;
        SourceLoc loc;
    };

    Iterator begin() const { return {m_objects.begin(), m_loc}; }
    Iterator end() const { return {m_objects.end(), SourceLoc()}; }
    Count getCount() const { return m_objects.getCount(); }
    ConstArrayView<const LexemeObj*> getObjects() const { return m_objects; }

private:
    friend struct Token;

    TriviaList() = default;
    TriviaList(ConstArrayView<const LexemeObj*> objects, SourceLoc loc)
        : m_objects(objects), m_loc(loc)
    {
    }

    static Trivia makeTrivia(const LexemeObj* object, SourceLoc loc)
    {
        Trivia trivia;
        trivia.m_object = object;
        trivia.m_loc = loc;
        return trivia;
    }

    ConstArrayView<const LexemeObj*> m_objects;
    SourceLoc m_loc;
};

inline RawToken Token::getRawToken() const
{
    RawToken raw;
    if (m_object)
    {
        raw.m_object = m_object->m_raw;
        raw.m_loc = m_loc;
        raw.m_flags = m_flags;
    }
    return raw;
}

static_assert(std::is_trivially_copyable_v<Lexeme>);
static_assert(std::is_trivially_copyable_v<Token>);

/// Owns the shared objects, spellings, and names for a set of lexical occurrences.
///
/// The pool must outlive its occurrences. Allocation and interning use mutable
/// tables and must be performed by one thread at a time.
class TokenPool : public RefObject
{
public:
    TokenPool();
    ~TokenPool();
    TokenPool(const TokenPool&) = delete;
    TokenPool& operator=(const TokenPool&) = delete;

    /// Interns a lexeme and returns its occurrence at `loc`.
    ///
    /// Requires a concrete kind. If supplied, `name` has the same text as
    /// `logicalSpelling`. The pool keeps the name and copies any spelling it
    /// does not already own.
    Lexeme createLexeme(
        LexemeTypeTag kind,
        UnownedStringSlice physicalSpelling,
        UnownedStringSlice logicalSpelling,
        SourceLoc loc = {},
        TokenFlags flags = 0,
        Name* name = nullptr);

    /// Interns a token with trivia in the supplied order.
    ///
    /// The raw token and all trivia objects must belong to this pool. Trivia
    /// must describe the bytes immediately before or after the raw token.
    Token createToken(
        RawToken raw,
        ConstArrayView<const LexemeObj*> leading = {},
        ConstArrayView<const LexemeObj*> trailing = {});

    /// Creates an occurrence without trivia from one spelling.
    Token createToken(
        TokenType kind,
        UnownedStringSlice spelling,
        SourceLoc loc = {},
        TokenFlags flags = 0);
    Token createToken(TokenType kind, Name* name, SourceLoc loc = {}, TokenFlags flags = 0);

    /// Creates an EOF occurrence with no trivia.
    EndOfFileToken createEndOfFile(SourceLoc loc = {}, TokenFlags flags = 0);

    /// Returns the unconsumed second `>` when a parser splits `>>`.
    ///
    /// The returned token starts at the second `>` in the original physical
    /// spelling and retains its trailing trivia.
    Token splitRightShift(OpRshToken token);

private:
    struct Impl;
    Impl* m_impl;
};

} // namespace Slang

#endif
