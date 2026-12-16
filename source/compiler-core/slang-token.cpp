// slang-token.cpp
#include "slang-token.h"

#include "slang-lexer.h"

namespace Slang
{

// We keep location and whitespace flags on individual occurrences so they can share the
// storage for spellings and trivia. For example, an identifier split by an escaped newline
// can share the name `value` with an unbroken identifier. Their physical spellings differ,
// so they need separate lexeme records. Once the lexemes are interned, we use their addresses
// to identify each combination of a raw lexeme and its leading and trailing trivia.
struct TokenPool::Impl
{
    /// Identifies a lexeme by kind, physical and logical spellings, and nullable name pointer.
    ///
    /// Lookup keys can borrow spelling bytes. The pool keeps the bytes alive for stored keys.
    /// Equal spellings must use the same slice to give equal keys the same hash.
    struct LexemeKey
    {
        LexemeTypeTag kind;
        UnownedStringSlice physical;
        UnownedStringSlice logical;
        Name* name;

        HashCode getHashCode() const
        {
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

    /// Identifies a token by its pooled raw lexeme and the ordered trivia on each side.
    ///
    /// Lookup keys can borrow the trivia arrays. Stored keys refer to arrays owned by the pool.
    struct TokenKey
    {
        const LexemeObj* raw;
        ConstArrayView<const LexemeObj*> leading;
        ConstArrayView<const LexemeObj*> trailing;

        HashCode getHashCode() const
        {
            auto hash = Slang::getHashCode(raw);
            // The leading count distinguishes where the raw lexeme divides the trivia.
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

    struct RetainedSource
    {
        ComPtr<ISlangBlob> buffer;
        RefPtr<NamePool::Storage> names;
    };
    List<RetainedSource> sources;

    /// An `EndOfDirective` token with an empty spelling, no trivia, no location, and no flags.
    ///
    /// The constructor of the pool creates this token, and each call to `createEndOfDirective`
    /// returns a copy of it that has the location and the flags that the caller passes.
    ///
    EndOfDirectiveToken endOfDirective;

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
    // While we construct the pool, we create the token that `createEndOfDirective` copies,
    // so that `createEndOfDirective` does not need to test whether the token exists yet.
    m_impl->endOfDirective =
        createToken(TokenType::EndOfDirective, UnownedStringSlice()).as<EndOfDirectiveToken>();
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

    // We use one slice for equal spellings so hashing and storage can each handle the bytes once.
    // We normalize both the borrowed lookup key and the stored key in this way.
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

    // The lookup only borrows the caller's text. The key we keep in the table needs
    // spelling storage owned by the pool, either through a retained name or in the arena.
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
    token.m_kind = raw.getTypeTag();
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

void TokenPool::retainSource(ISlangBlob* blob, const NamePool* namePool)
{
    m_impl->sources.add(Impl::RetainedSource{
        .buffer = ComPtr<ISlangBlob>(blob),
        .names = namePool ? namePool->m_storage.get() : nullptr});
}

UnownedStringSlice TokenPool::storeScrubbedSpelling(UnownedStringSlice spelling)
{
    return m_impl->copySpelling(spelling);
}

SourceTokenBlock* TokenPool::createSourceTokenBlock(
    const char* begin,
    SourceLoc startLoc,
    const char* firstCluster)
{
    auto storage =
        m_impl->arena.allocateAligned(sizeof(SourceTokenBlock), alignof(SourceTokenBlock));
    auto block = new (storage) SourceTokenBlock;
    block->pool = this;
    block->begin = begin;
    block->startLoc = startLoc;
    // The first slot starts at `firstCluster`, the beginning of the first
    // token's leading trivia. Every later slot starts where the preceding
    // token's trailing trivia ends.
    block->splits[0] = uint32_t(firstCluster - begin);
    return block;
}

const IndexedScrubbedSpelling* TokenPool::createIndexedScrubbedSpelling(
    UnownedStringSlice logical,
    Name* name)
{
    auto storage = m_impl->arena.allocateAligned(
        sizeof(IndexedScrubbedSpelling),
        alignof(IndexedScrubbedSpelling));
    return new (storage) IndexedScrubbedSpelling{logical, name};
}

TriviaList TokenPool::readSourceTrivia(UnownedStringSlice spelling, SourceLoc loc)
{
    if (spelling.getLength() == 0)
        return {};
    // We copy the pointer array because the temporary list dies when we return.
    // The lexeme records themselves already belong to the pool.
    const auto trivia = Lexer::readTriviaRange(this, spelling, loc);
    const auto count = trivia.getCount();
    auto objects = m_impl->arena.allocateAndCopyArray(trivia.getBuffer(), count);
    return TriviaList(makeConstArrayView(objects, count), loc);
}

EndOfDirectiveToken TokenPool::createEndOfDirective(SourceLoc loc, TokenFlags flags)
{
    // Every token that this function creates has the same kind, the same empty spelling,
    // and no trivia, so two of these tokens can differ only in location and flags.
    // A call to `createToken` would search the table of lexemes and the table of tokens
    // to find the `TokenObj` that all of them share. A client can request one `EndOfDirective`
    // token for every line of the input that it reads, so we avoid both searches by
    // copying the token that the constructor created.
    //
    auto token = m_impl->endOfDirective;
    token.m_loc = loc;
    token.m_flags = flags;
    return token;
}

EndOfFileToken TokenPool::createEndOfFile(SourceLoc loc, TokenFlags flags)
{
    return createToken(TokenType::EndOfFile, UnownedStringSlice(), loc, flags).as<EndOfFileToken>();
}

Token TokenPool::createEndOfFileAt(Token boundary)
{
    SLANG_RELEASE_ASSERT(boundary.getPool() == this);
    if (boundary.is<EndOfFileToken>())
        return boundary;

    auto lexeme = createLexeme(
        TokenType::EndOfFile,
        boundary.getPhysicalSpelling(),
        boundary.getLogicalSpelling(),
        boundary.getLoc(),
        boundary.getFlags(),
        boundary.getNameOrNull());
    return createToken(lexeme.as<RawToken>());
}

Token TokenPool::splitRightShift(OpRshToken token)
{
    SLANG_RELEASE_ASSERT(token.getPool() == this);
    SLANG_RELEASE_ASSERT(token.getLogicalSpelling() == toSlice(">>"));
    const auto physical = token.getPhysicalSpelling();
    SLANG_RELEASE_ASSERT(physical.getLength() >= 2);
    SLANG_RELEASE_ASSERT(physical[physical.getLength() - 1] == '>');

    // An escaped newline can separate the characters. We locate the second `>` one byte
    // before the end of the physical spelling.
    const auto range = token.getSpellingRange();
    const auto loc = range.begin.isValid() ? range.end + -1 : range.begin;
    const auto spelling = toSlice(">");
    auto second = createLexeme(TokenType::OpGreater, spelling, spelling, loc, token.getFlags())
                      .as<RawOpGreater>();
    return createToken(second, {}, materializeTrailingTrivia(token).getObjects());
}

Token Token::getUnbackedEndOfFile()
{
    static const LexemeObj lexeme(nullptr, TokenType::EndOfFile, {}, {}, nullptr);
    static const TokenObj object(&lexeme, {}, {}, 0);
    Token token;
    token.m_object = &object;
    token.m_kind = TokenType::EndOfFile;
    return token;
}

RawToken TokenPool::materializeRawToken(Token token)
{
    // Materializing a raw lexeme preserves the location and flags of the
    // token. We need to intern a lexeme only for tokens stored by byte range.
    const auto owner = token.getPool();
    SLANG_RELEASE_ASSERT(!owner || owner == this);
    if (token.hasSourceRanges())
    {
        return createLexeme(
                   token.getTypeTag(),
                   token.getPhysicalSpelling(),
                   token.getLogicalSpelling(),
                   token.getLoc(),
                   token.getFlags(),
                   token.getNameOrNull())
            .as<RawToken>();
    }

    RawToken raw;
    if (token.m_object)
    {
        raw.m_object = token.m_object->m_raw;
        raw.m_loc = token.m_loc;
        raw.m_flags = token.m_flags;
    }
    return raw;
}

TriviaList TokenPool::materializeLeadingTrivia(Token token)
{
    const auto owner = token.getPool();
    SLANG_RELEASE_ASSERT(!owner || owner == this);
    // Leading trivia ends at the start of the physical spelling. We subtract
    // the trivia length from the token's location to locate the first lexeme.
    if (token.hasSourceRanges())
    {
        const auto end = token.getSourceSpellingStart();
        const auto length = token.getSourceLeadingLength();
        const auto start = end - length;
        const SourceLoc loc = token.m_loc.isValid() ? token.m_loc + -length : token.m_loc;
        return readSourceTrivia(UnownedStringSlice(start, end), loc);
    }
    if (!token.m_object)
        return {};
    // The location points to the start of the spelling. We subtract the
    // total byte count of the leading trivia to locate its first lexeme.
    const auto tokenLoc = token.getLoc();
    const auto firstTriviaLoc =
        tokenLoc.isValid() ? tokenLoc + -token.m_object->m_leadingLength : tokenLoc;
    return TriviaList(token.m_object->m_leading, firstTriviaLoc);
}

TriviaList TokenPool::materializeTrailingTrivia(Token token)
{
    const auto owner = token.getPool();
    SLANG_RELEASE_ASSERT(!owner || owner == this);
    // The first trailing lexeme follows every byte the lexer consumed for
    // the raw token, including any escaped newlines.
    if (token.hasSourceRanges())
    {
        const auto start = token.getSourceSpellingStart() + token.getSourceSpellingLength();
        const UnownedStringSlice trivia(start, token.getSourceTrailingLength());
        return readSourceTrivia(trivia, token.getSpellingRange().end);
    }
    if (!token.m_object)
        return {};
    // The first trailing lexeme starts at the byte after the physical spelling.
    return TriviaList(token.m_object->m_trailing, token.getSpellingRange().end);
}

} // namespace Slang
