// slang-token.cpp
#include "slang-token.h"

namespace Slang
{

// We share the spelling of an identifier such as `value` wherever it appears
// in a compilation. The occurrences still have separate locations and may
// have different comments or whitespace attached. We intern the individual
// lexemes first, then use their addresses to identify a token and its trivia.
struct TokenPool::Impl
{
    struct LexemeKey
    {
        LexemeTypeTag kind;
        UnownedStringSlice physical;
        UnownedStringSlice logical;
        Name* name;

        HashCode getHashCode() const
        {
            // We hash the physical bytes once when the two slices refer to the
            // same text. The full equality test still distinguishes spliced spellings.
            auto hash = combineHash(Slang::getHashCode(kind), physical.getHashCode());
            if (physical.begin() != logical.begin() || physical.getLength() != logical.getLength())
                hash = combineHash(hash, logical.getHashCode());
            return combineHash(hash, Slang::getHashCode(name));
        }

        bool operator==(const LexemeKey& other) const
        {
            if (kind != other.kind || name != other.name)
                return false;
            return physical == other.physical && logical == other.logical;
        }
    };

    struct TokenKey
    {
        const LexemeObj* raw;
        ConstArrayView<const LexemeObj*> leading;
        ConstArrayView<const LexemeObj*> trailing;

        HashCode getHashCode() const
        {
            auto hash = Slang::getHashCode(raw);
            hash = combineHash(hash, Slang::getHashCode(leading.getCount()));
            for (auto trivia : leading)
                hash = combineHash(hash, Slang::getHashCode(trivia));
            for (auto trivia : trailing)
                hash = combineHash(hash, Slang::getHashCode(trivia));
            return hash;
        }

        bool operator==(const TokenKey& other) const
        {
            if (raw != other.raw)
                return false;
            return leading == other.leading && trailing == other.trailing;
        }
    };

    MemoryArena arena{16 * 1024};
    Dictionary<LexemeKey, const LexemeObj*> lexemes;
    Dictionary<TokenKey, const TokenObj*> tokens;
    List<RefPtr<Name>> names;

    UnownedStringSlice copySpelling(UnownedStringSlice spelling)
    {
        return UnownedStringSlice(
            arena.allocateString(spelling.begin(), spelling.getLength()),
            spelling.getLength());
    }
};

char const* TokenTypeToString(TokenType type)
{
    return getLexemeTypeTagDescription(type);
}

TokenPool::TokenPool()
    : m_impl(new Impl())
{
}

TokenPool::~TokenPool()
{
    delete m_impl;
}

Lexeme TokenPool::createLexeme(
    LexemeTypeTag kind,
    UnownedStringSlice physicalSpelling,
    UnownedStringSlice logicalSpelling,
    SourceLoc loc,
    TokenFlags flags,
    Name* name)
{
    SLANG_RELEASE_ASSERT(LexemeTypes::Lexeme.contains(kind));

    // We make equal spellings refer to one byte sequence. That gives lookup
    // and insertion the same hash even when a caller passed two separate buffers.
    const bool hasOneSpelling = physicalSpelling == logicalSpelling;
    if (hasOneSpelling)
        logicalSpelling = physicalSpelling;
    Impl::LexemeKey key{kind, physicalSpelling, logicalSpelling, name};

    Lexeme lexeme;
    lexeme.m_loc = loc;
    lexeme.m_flags = flags;
    if (auto existing = m_impl->lexemes.tryGetValue(key))
    {
        lexeme.m_object = *existing;
        return lexeme;
    }

    // Lookup can borrow the caller's text. Before keeping the key in the
    // table we refer to the interned name's text or store a copy in the arena.
    if (name)
    {
        SLANG_RELEASE_ASSERT(name->text.getUnownedSlice() == logicalSpelling);
        m_impl->names.add(name);
        key.logical = name->text.getUnownedSlice();
    }
    else
    {
        key.logical = m_impl->copySpelling(logicalSpelling);
    }
    key.physical = hasOneSpelling ? key.logical : m_impl->copySpelling(physicalSpelling);

    auto storage = m_impl->arena.allocateAligned(sizeof(LexemeObj), alignof(LexemeObj));
    lexeme.m_object = new (storage) LexemeObj(this, kind, key.physical, key.logical, name);
    m_impl->lexemes.add(key, lexeme.m_object);
    return lexeme;
}

Token TokenPool::createToken(
    RawToken raw,
    ConstArrayView<const LexemeObj*> leading,
    ConstArrayView<const LexemeObj*> trailing)
{
    SLANG_RELEASE_ASSERT(raw.getPool() == this);

    // A lookup hit uses the exact trivia pointers validated when the token was
    // first allocated. Only new combinations need another pass over the arrays.
    Impl::TokenKey key{raw.getObject(), leading, trailing};
    Token token;
    token.m_loc = raw.getLoc();
    token.m_flags = raw.getFlags();
    if (auto existing = m_impl->tokens.tryGetValue(key))
    {
        token.m_object = *existing;
        return token;
    }

    Index leadingLength = 0;
    for (auto trivia : leading)
    {
        SLANG_RELEASE_ASSERT(trivia);
        SLANG_RELEASE_ASSERT(trivia->m_pool == this);
        SLANG_RELEASE_ASSERT(LexemeTypes::Trivia.contains(trivia->getTypeTag()));
        leadingLength += trivia->getPhysicalSpelling().getLength();
    }
    for (auto trivia : trailing)
    {
        SLANG_RELEASE_ASSERT(trivia);
        SLANG_RELEASE_ASSERT(trivia->m_pool == this);
        SLANG_RELEASE_ASSERT(LexemeTypes::Trivia.contains(trivia->getTypeTag()));
    }

    // The dictionary key refers to the same stored arrays as the token object.
    key.leading = makeConstArrayView(
        m_impl->arena.allocateAndCopyArray(leading.getBuffer(), leading.getCount()),
        leading.getCount());
    key.trailing = makeConstArrayView(
        m_impl->arena.allocateAndCopyArray(trailing.getBuffer(), trailing.getCount()),
        trailing.getCount());
    auto storage = m_impl->arena.allocateAligned(sizeof(TokenObj), alignof(TokenObj));
    token.m_object = new (storage) TokenObj{key.raw, key.leading, key.trailing, leadingLength};
    m_impl->tokens.add(key, token.m_object);
    return token;
}

Token TokenPool::createToken(
    TokenType kind,
    UnownedStringSlice spelling,
    SourceLoc loc,
    TokenFlags flags)
{
    return createToken(createLexeme(kind, spelling, spelling, loc, flags).as<RawToken>());
}

Token TokenPool::createToken(TokenType kind, Name* name, SourceLoc loc, TokenFlags flags)
{
    SLANG_RELEASE_ASSERT(name);
    const auto spelling = name->text.getUnownedSlice();
    return createToken(createLexeme(kind, spelling, spelling, loc, flags, name).as<RawToken>());
}

EndOfFileToken TokenPool::createEndOfFile(SourceLoc loc, TokenFlags flags)
{
    return createToken(TokenType::EndOfFile, UnownedStringSlice(), loc, flags).as<EndOfFileToken>();
}

Token TokenPool::splitRightShift(OpRshToken token)
{
    // When parsing `Box<Box<int>>`, we use the first `>` to finish the inner
    // argument list. A splice may separate the two characters, so we use the
    // last byte of the physical spelling to locate the outer closer.
    SLANG_RELEASE_ASSERT(token.getPool() == this);
    SLANG_RELEASE_ASSERT(token.getLogicalSpelling() == toSlice(">>"));
    const auto physical = token.getPhysicalSpelling();
    SLANG_RELEASE_ASSERT(physical.getLength() >= 2);
    SLANG_RELEASE_ASSERT(physical[physical.getLength() - 1] == '>');
    const auto range = token.getSpellingRange();
    const auto loc = range.begin.isValid() ? range.end + -1 : range.begin;
    const auto spelling = toSlice(">");
    auto second = createLexeme(TokenType::OpGreater, spelling, spelling, loc, token.getFlags())
                      .as<RawOpGreater>();
    return createToken(second, {}, token.getTrailingTrivia().getObjects());
}

TriviaList Token::getLeadingTrivia() const
{
    if (!m_object)
        return {};
    const SourceLoc first = m_loc.isValid() ? m_loc + -m_object->m_leadingLength : m_loc;
    return TriviaList(m_object->m_leading, first);
}

TriviaList Token::getTrailingTrivia() const
{
    if (!m_object)
        return {};
    return TriviaList(m_object->m_trailing, getSpellingRange().end);
}

} // namespace Slang
