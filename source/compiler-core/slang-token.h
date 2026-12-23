// slang-token.h
#ifndef SLANG_TOKEN_H_INCLUDED
#define SLANG_TOKEN_H_INCLUDED

// A `Lexeme` records one occurrence of a raw token or trivia. A `Token` groups
// a raw token with its leading and trailing trivia. Each occurrence carries its
// own location and whitespace flags. `TokenPool` owns the shared records for
// spellings and trivia, so the pool must outlive the occurrences that use them.
// The generated wrappers give those occurrences a more specific kind.
// For example, `RawIdentifier` is a lexeme and `IdentifierToken` can carry trivia.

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
/// Each occurrence keeps its own location and whitespace flags, and borrows its kind,
/// spellings, and name from the pool.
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

    /// Returns the lexeme's name if one was supplied, or `nullptr`.
    Name* getNameOrNull() const { return m_object ? m_object->getNameOrNull() : nullptr; }

    /// Returns the location and the extent of the physical spelling in bytes.
    ///
    /// The end is one byte past the spelling. A synthesized lexeme uses the supplied spelling.
    /// A token loaded from a module uses its stored logical spelling for both forms.
    /// An occurrence without a location has an invalid range.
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

    /// Returns the occurrence as `T` when its kind belongs to that class, or an empty `T`.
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

/// The pooled record for a raw lexeme and its ordered leading and trailing trivia.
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
/// The token keeps its own location and flags. A pool normally owns the shared record.
/// A reader without a token array uses a static EOF record with no pool.
struct Token
{
    static constexpr LexemeType type = LexemeTypes::Token;

    explicit operator bool() const { return m_object != nullptr; }
    /// Returns the shared record for the raw token and its attached trivia.
    ///
    /// For an empty token, the result is `nullptr`. A `TokenReader` with
    /// no token array returns a static EOF record with no owning pool.
    const TokenObj* tryGetPooledObject() const { return m_object; }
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

    /// Returns the raw lexeme's name if one was supplied, or `nullptr`.
    Name* getNameOrNull() const { return m_object ? m_object->m_raw->getNameOrNull() : nullptr; }

    /// Returns the same nullable name as `getNameOrNull()`.
    Name* getName() const { return getNameOrNull(); }

    /// Returns the byte range of the physical spelling, excluding attached trivia.
    ///
    /// The end is one byte past the spelling. An invalid location gives an invalid range.
    SourceRange getSpellingRange() const
    {
        return m_loc.isValid() ? SourceRange(m_loc, m_loc + getPhysicalSpellingLength())
                               : SourceRange();
    }

    /// Returns a token with the same location and shared record and with the supplied flags.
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

    /// Returns the occurrence as `T` when its kind belongs to that class, or an empty `T`.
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
    friend struct TokenReader;

    static Token getUnbackedEndOfFile();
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
    /// Tracks the current trivia object and its location within the input.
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
    friend class TokenPool;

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
    /// Requires a concrete kind. If supplied, `name` must have the same text as
    /// `logicalSpelling`. Equal kinds, spelling bytes, and name pointers share a record.
    /// The pool retains the name and owns the spelling bytes.
    Lexeme createLexeme(
        LexemeTypeTag kind,
        UnownedStringSlice physicalSpelling,
        UnownedStringSlice logicalSpelling,
        SourceLoc loc = {},
        TokenFlags flags = 0,
        Name* name = nullptr);

    /// Interns a token with trivia in the supplied order.
    ///
    /// Requires a nonempty raw lexeme and trivia objects from this pool. The leading and
    /// trailing trivia describe the bytes immediately before and after the raw lexeme.
    /// The caller can reuse the arrays after the call.
    Token createToken(
        RawToken raw,
        ConstArrayView<const LexemeObj*> leading = {},
        ConstArrayView<const LexemeObj*> trailing = {});

    // Callers can inspect the kind, spelling, location, and flags on `Token`.
    // To get a separate raw lexeme or a list of trivia, they call the owning
    // `TokenPool`. Any pool can serve a token that has no owner.

    /// Returns the raw lexeme with the location and flags from `token`.
    ///
    /// A token with an owner must belong to this pool. For a nonempty token,
    /// the result shares the raw lexeme record. For an empty token, the result is empty.
    RawToken materializeRawToken(Token token);

    /// Returns the trivia attached before the raw lexeme of `token`.
    ///
    /// A token with an owner must belong to this pool. The result is a view
    /// into storage that remains valid for the life of the pool. An empty
    /// token or an EOF without a pool has no trivia.
    TriviaList materializeLeadingTrivia(Token token);

    /// Returns the trivia attached after the raw lexeme of `token`.
    ///
    /// The ownership, lifetime, and empty results follow the same rules
    /// as `materializeLeadingTrivia`.
    TriviaList materializeTrailingTrivia(Token token);

    /// Creates a token without trivia, using `spelling` for both spellings.
    ///
    /// Requires a raw token kind. The supplied bytes define the spelling at `loc`.
    Token createToken(
        TokenType kind,
        UnownedStringSlice spelling,
        SourceLoc loc = {},
        TokenFlags flags = 0);

    /// Creates a token without trivia, using the text of `name` for both spellings.
    ///
    /// Requires a raw token kind and a non-null name.
    Token createToken(TokenType kind, Name* name, SourceLoc loc = {}, TokenFlags flags = 0);

    /// Create an `EndOfDirective` token with an empty spelling and no trivia.
    ///
    /// The token has the location `loc` and the flags `flags`. All of the tokens that
    /// this function creates in one pool share one `TokenObj`.
    ///
    EndOfDirectiveToken createEndOfDirective(SourceLoc loc, TokenFlags flags);

    /// Creates an EOF occurrence with no trivia.
    EndOfFileToken createEndOfFile(SourceLoc loc = {}, TokenFlags flags = 0);

    /// Represents the end of a token range at `boundary`.
    ///
    /// `boundary` must be a token from this pool. An existing EOF is returned as supplied.
    /// For other kinds, the EOF keeps the location, flags, spellings, and name of
    /// `boundary` and has no trivia.
    Token createEndOfFileAt(Token boundary);

    /// Returns the unconsumed second `>` from a `>>` token in this pool.
    ///
    /// Requires logical spelling `>>` and a physical spelling of at least two bytes
    /// ending at the second `>`.
    ///
    /// In `Box<Box<int>>`, the first `>` closes the inner argument list. Its leading trivia
    /// belongs to the consumed text. The returned token starts at the second `>` in the
    /// physical spelling and keeps the original whitespace flags and trailing trivia.
    Token splitRightShift(OpRshToken token);

private:
    struct Impl;
    Impl* m_impl;
};

} // namespace Slang

#endif
