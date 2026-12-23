// slang-token.h
#ifndef SLANG_TOKEN_H_INCLUDED
#define SLANG_TOKEN_H_INCLUDED

// A `Lexeme` records one occurrence of a raw token or trivia. A `Token` groups
// a raw token with its leading and trailing trivia. Each occurrence carries its
// own location and whitespace flags. `TokenPool` owns the interned lexeme and
// token records. It also owns the blocks that describe tokens and trivia by
// byte range. The pool must outlive occurrences that use either representation.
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

/// The logical spelling and optional name of a token whose physical spelling includes a splice.
struct IndexedScrubbedSpelling
{
    UnownedStringSlice logical;
    Name* name;
};

/// The byte ranges of consecutive tokens and their trivia from one input view.
///
/// All offsets are relative to the start of the input view. For slot `i`,
/// `splits[i]` and `splits[i + 1]` bound the token and all of its trivia.
/// The token's location gives the start of its physical spelling, and
/// `spellingLengths[i]` gives the number of bytes in that spelling.
/// The leading trivia runs from `splits[i]` to the start of the physical spelling.
/// The trailing trivia runs from the end of the physical spelling to `splits[i + 1]`.
/// Adjacent slots share the offset where one token's trailing trivia ends and
/// the next token's leading trivia begins.
///
/// The lexer fills slots in input order. It writes a slot and its closing
/// split before returning the occurrence that refers to them. Later appends
/// leave both splits of every returned occurrence unchanged.
struct SourceTokenBlock
{
    using SlotIndex = uint8_t;
    static constexpr UInt kCapacity = UInt(UINT8_MAX) + 1;

    TokenPool* pool;
    const char* begin;
    SourceLoc startLoc;
    uint32_t splits[kCapacity + 1];
    uint32_t spellingLengths[kCapacity];
    // For each slot, the token's storage tag selects the active member.
    union Payload
    {
        Name* name;
        const IndexedScrubbedSpelling* scrubbed;
    };
    Payload payloads[kCapacity];
};

/// A raw token occurrence with its leading and trailing trivia.
///
/// The default value is empty and tests as false. EOF is a non-empty token and
/// can have leading trivia. The location and spellings refer to the raw token.
/// The flags describe logical whitespace, which may change during preprocessing
/// independently of the physical trivia.
/// The token pool owns the backing storage. A reader without a token array
/// uses a static EOF record with no pool. Tokens read directly from an input
/// view can keep trivia as byte ranges that the pool can materialize on demand.
struct Token
{
    static constexpr LexemeType type = LexemeTypes::Token;

    explicit operator bool() const { return m_kind != TokenType::Unknown; }

    /// Returns the `TokenObj` record backing this occurrence, if present.
    ///
    /// Returns `nullptr` for empty tokens and tokens backed by byte ranges.
    /// The static EOF used by a reader with no token array has a record and no owning pool.
    const TokenObj* tryGetPooledObject() const { return hasSourceRanges() ? nullptr : m_object; }
    SourceLoc getLoc() const { return m_loc; }
    TokenFlags getFlags() const { return m_flags; }
    TokenPool* getPool() const
    {
        if (hasSourceRanges())
            return m_sourceBlock->pool;
        return m_object ? m_object->m_raw->m_pool : nullptr;
    }
    TokenType getTypeTag() const { return m_kind; }
    /// Returns the bytes the lexer consumed or the spelling supplied for a synthesized token.
    ///
    /// The byte after a spelling in the input buffer may belong to the next lexeme.
    UnownedStringSlice getPhysicalSpelling() const
    {
        if (hasSourceRanges())
            return UnownedStringSlice(getSourceSpellingStart(), getSourceSpellingLength());
        return m_object ? m_object->m_raw->getPhysicalSpelling() : UnownedStringSlice();
    }
    /// Returns the logical spelling, with escaped newlines removed from lexed input.
    ///
    /// The slice length marks the end of the spelling, which may be followed
    /// immediately by more input.
    UnownedStringSlice getLogicalSpelling() const
    {
        if (m_storage == Storage::Pooled)
            return m_object ? m_object->m_raw->getLogicalSpelling() : UnownedStringSlice();
        if (m_storage == Storage::IndexedScrubbedSource)
            return m_sourceBlock->payloads[m_sourceSlot].scrubbed->logical;
        return getPhysicalSpelling();
    }

    Index getPhysicalSpellingLength() const { return getPhysicalSpelling().getLength(); }
    Index getLogicalSpellingLength() const { return getLogicalSpelling().getLength(); }
    bool hasLogicalSpelling() const { return getLogicalSpellingLength() != 0; }

    /// Returns the interned name associated with the token, or `nullptr`.
    Name* getNameOrNull() const
    {
        if (m_storage == Storage::IndexedSource)
            return m_sourceBlock->payloads[m_sourceSlot].name;
        if (m_storage == Storage::IndexedScrubbedSource)
            return m_sourceBlock->payloads[m_sourceSlot].scrubbed->name;
        return m_object ? m_object->m_raw->getNameOrNull() : nullptr;
    }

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

    /// Returns a copy of the token with new logical whitespace flags.
    ///
    /// The copy uses the same location, spellings, and physical trivia.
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

    // Selects the backing record and, for an indexed token, the slot's payload.
    enum class Storage : uint8_t
    {
        Pooled,
        IndexedSource,
        IndexedScrubbedSource,
    };

    bool hasSourceRanges() const { return m_storage != Storage::Pooled; }
    // The lexer set `m_loc` by adding the spelling's byte offset to the view's
    // starting location. Recovering the offset from `m_loc` saves storing it
    // in the block. The location must stay at the start of the spelling,
    // including when the preprocessor replaces the flags during macro expansion.
    uint32_t getSourceOffset() const { return m_loc.getRaw() - m_sourceBlock->startLoc.getRaw(); }
    const char* getSourceSpellingStart() const { return m_sourceBlock->begin + getSourceOffset(); }
    Index getSourceSpellingLength() const { return m_sourceBlock->spellingLengths[m_sourceSlot]; }
    Index getSourceLeadingLength() const
    {
        return getSourceOffset() - m_sourceBlock->splits[m_sourceSlot];
    }
    Index getSourceTrailingLength() const
    {
        const auto spellingEnd = getSourceOffset() + m_sourceBlock->spellingLengths[m_sourceSlot];
        return m_sourceBlock->splits[m_sourceSlot + 1] - spellingEnd;
    }

    static Token getUnbackedEndOfFile();
    union
    {
        const TokenObj* m_object = nullptr;
        const SourceTokenBlock* m_sourceBlock;
    };
    SourceLoc m_loc;
    TokenFlags m_flags = 0;
    Storage m_storage = Storage::Pooled;
    // Lookahead can test the kind without reading either form of backing storage.
    TokenType m_kind = TokenType::Unknown;
    SourceTokenBlock::SlotIndex m_sourceSlot = 0;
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
    /// Requires a token owned by this pool, or an occurrence with no pool.
    /// The result is empty for an empty token. The pool reuses an existing raw
    /// lexeme record when present and interns one for a token backed by byte ranges.
    RawToken materializeRawToken(Token token);

    /// Returns the trivia attached before the raw lexeme of `token`.
    ///
    /// Requires a token owned by this pool, or an occurrence with no pool.
    /// When the token describes its trivia by byte range, the pool rescans
    /// a nonempty leading range on each call and allocates an array of interned
    /// lexeme pointers. The result is a view into storage that remains valid
    /// for the life of the pool. An empty token or an EOF without a pool has
    /// no trivia.
    TriviaList materializeLeadingTrivia(Token token);

    /// Returns the trivia attached after the raw lexeme of `token`.
    ///
    /// The ownership, scanning, result lifetime, and empty results follow
    /// the same rules as `materializeLeadingTrivia`.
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
    friend struct Lexer;

    /// Retains one scan's input bytes and interned names for the lifetime of the pool.
    ///
    /// Requires that `blob` owns the decoded bytes used by the lexer. If
    /// `namePool` is supplied, the token pool keeps a reference to the dictionary,
    /// which owns the names already interned and any the lexer adds during the scan.
    void retainSource(ISlangBlob* blob, const NamePool* namePool);

    /// Copies a spelling into the pool after the lexer has removed its escaped newlines.
    UnownedStringSlice storeScrubbedSpelling(UnownedStringSlice spelling);

    /// Allocates a block for consecutive tokens from one input view.
    ///
    /// `begin` and `startLoc` identify byte zero of the input view. The first
    /// slot's leading trivia starts at `leadingStart` within that view.
    SourceTokenBlock* createSourceTokenBlock(
        const char* begin,
        SourceLoc startLoc,
        const char* leadingStart);

    /// Records the given token's spelling and trivia ranges in `block`.
    ///
    /// Requires the next unwritten `slot` of a block allocated by this pool.
    /// `loc` and `physical.begin()` identify the same byte of the input view.
    /// The physical spelling lies between the slot's first split and
    /// `trailingEnd`, the byte just after the trailing trivia. That offset
    /// is also the next slot's first split when the block has room.
    ///
    /// Matching start pointers for `physical` and `logical` indicate that the
    /// lexer passed the unspliced physical slice for both spellings. If the
    /// lexer removed splices, it passes a separate slice stored in the pool.
    /// The returned token refers to `block` and `slot`.
    Token createIndexedSourceToken(
        SourceTokenBlock& block,
        UInt slot,
        TokenType kind,
        SourceLoc loc,
        TokenFlags flags,
        UnownedStringSlice physical,
        UnownedStringSlice logical,
        Name* name,
        const char* trailingEnd);

    /// Allocates a record for a pool-owned logical spelling and an optional name.
    const IndexedScrubbedSpelling* createIndexedScrubbedSpelling(
        UnownedStringSlice logical,
        Name* name);

    /// Rescans the trivia bytes beginning at `loc` and stores the result in the pool.
    TriviaList readSourceTrivia(UnownedStringSlice spelling, SourceLoc loc);

    struct Impl;
    Impl* m_impl;
};

SLANG_FORCE_INLINE Token TokenPool::createIndexedSourceToken(
    SourceTokenBlock& block,
    UInt slot,
    TokenType kind,
    SourceLoc loc,
    TokenFlags flags,
    UnownedStringSlice physical,
    UnownedStringSlice logical,
    Name* name,
    const char* trailingEnd)
{
    // We set the first split when we allocated the block or recorded the
    // preceding token. We set the closing split before returning the new
    // token, so later appends can leave its range intact.
    SLANG_ASSERT(block.pool == this);
    SLANG_ASSERT(slot < SourceTokenBlock::kCapacity);
    SLANG_ASSERT(physical.begin() == block.begin + (loc.getRaw() - block.startLoc.getRaw()));
    SLANG_ASSERT(block.begin + block.splits[slot] <= physical.begin());
    SLANG_ASSERT(physical.end() <= trailingEnd);
    block.splits[slot + 1] = uint32_t(trailingEnd - block.begin);
    block.spellingLengths[slot] = uint32_t(physical.getLength());

    Token token;
    token.m_sourceBlock = &block;
    token.m_sourceSlot = SourceTokenBlock::SlotIndex(slot);
    token.m_loc = loc;
    token.m_flags = flags;
    token.m_kind = kind;
    // The lexer uses the physical slice itself when no splice was removed.
    // A scrubbed spelling has separate storage in the arena.
    if (physical.begin() == logical.begin())
    {
        block.payloads[slot].name = name;
        token.m_storage = Token::Storage::IndexedSource;
    }
    else
    {
        block.payloads[slot].scrubbed = createIndexedScrubbedSpelling(logical, name);
        token.m_storage = Token::Storage::IndexedScrubbedSource;
    }
    return token;
}

} // namespace Slang

#endif
