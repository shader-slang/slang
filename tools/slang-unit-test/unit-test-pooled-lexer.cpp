// The tests cover reads of individual lexemes and tokens with trivia. They
// reconstruct spelling and locations, check which occurrences share storage,
// and verify the order of newline markers and EOF.

#include "compiler-core/slang-lexer.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(lexerReadsEmptyTokenRangesAsEndOfFile, NoRenderApi)
{
    TokenReader reader{TokenSpan{}};
    SLANG_CHECK(reader.isAtEnd());
    const auto eof = reader.peekToken().as<EndOfFileToken>();
    SLANG_CHECK_ABORT(bool(eof));
    const auto eofObject = eof.tryGetPooledObject();
    SLANG_CHECK_ABORT(eofObject);
    SLANG_CHECK(!eof.getLoc().isValid());
    SLANG_CHECK(eof.getPool() == nullptr);

    // The reader has no token array, so it reports a static EOF that belongs
    // to no pool. Any pool can return its raw lexeme and empty trivia lists.
    TokenPool pool;
    SLANG_CHECK(pool.materializeRawToken(eof).is<RawEndOfFile>());
    SLANG_CHECK(pool.materializeLeadingTrivia(eof).getCount() == 0);
    SLANG_CHECK(pool.materializeTrailingTrivia(eof).getCount() == 0);
    SLANG_CHECK(reader.advanceIf<EndOfFileToken>().tryGetPooledObject() == eofObject);
    SLANG_CHECK(reader.peekToken().tryGetPooledObject() == eofObject);

    TokenReader empty;
    SLANG_CHECK(empty.isAtEnd());
    SLANG_CHECK(empty.peekToken().tryGetPooledObject() == eofObject);
    SLANG_CHECK(empty.advanceToken().tryGetPooledObject() == eofObject);
    SLANG_CHECK(empty.peekToken().tryGetPooledObject() == eofObject);
}

SLANG_UNIT_TEST(lexerKeepsBothSpellingsOfRangeBoundary, NoRenderApi)
{
    // `TokenPool::createEndOfFileAt` creates an EOF token from a token of another kind.
    // This test checks that the EOF token has the physical spelling, the logical spelling,
    // the location, and the flags of the token that it was created from.

    TokenPool pool;
    const auto loc = SourceLoc::fromRaw(10);
    // An escaped newline precedes the `>`, so that its physical and logical spellings differ.
    const auto physical = toSlice("\\\n>");
    const auto logical = toSlice(">");
    const auto flags = TokenFlag::AtStartOfLine;
    const auto lexeme = pool.createLexeme(TokenType::OpGreater, physical, logical, loc, flags);
    const auto boundary = pool.createToken(lexeme.as<RawToken>());
    const auto eof = pool.createEndOfFileAt(boundary);

    SLANG_CHECK(eof.is<EndOfFileToken>());
    SLANG_CHECK(eof.getPhysicalSpelling() == physical);
    SLANG_CHECK(eof.getLogicalSpelling() == logical);
    SLANG_CHECK(eof.getSpellingRange().begin == loc);
    SLANG_CHECK(eof.getSpellingRange().end == loc + physical.getLength());
    SLANG_CHECK(eof.getFlags() == flags);
}

SLANG_UNIT_TEST(lexerPooledValues, NoRenderApi)
{
    TokenPool pool;
    NamePool names;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    const auto input = toSlice("\n  val\\\nue /\\\n* gap */\r\n\nvalue\nvalue\nvalue\n\n// end");
    auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), input);
    auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer lexer;

    lexer.initialize(view, &sink, &names, &pool);
    auto lexemes = lexer.readAllLexemes();
    SLANG_CHECK(lexemes.getLast().is<RawEndOfFile>());
    StringBuilder reconstructedLexemes;
    for (auto lexeme : lexemes)
        reconstructedLexemes.append(lexeme.getPhysicalSpelling());
    SLANG_CHECK(reconstructedLexemes.getUnownedSlice() == input);

    lexer.initialize(view, &sink, &names, &pool);
    auto tokens = lexer.readAllTokens();
    SLANG_CHECK_ABORT(tokens.m_tokens.getCount() == 5);
    const Token& first = tokens.m_tokens[0];
    const Token& third = tokens.m_tokens[2];
    const Token& fourth = tokens.m_tokens[3];

    // The two forms of "value" share a name. A line splice makes their physical
    // spellings distinct, and the two later unspliced tokens have equal trivia.
    SLANG_CHECK(first.getLogicalSpelling() == "value");
    SLANG_CHECK(first.getPhysicalSpelling() == "val\\\nue");
    SLANG_CHECK(first.getName() != nullptr);
    SLANG_CHECK(first.getName() == third.getName());
    SLANG_CHECK(
        pool.materializeRawToken(first).getObject() != pool.materializeRawToken(third).getObject());
    SLANG_CHECK(third.tryGetPooledObject() == fourth.tryGetPooledObject());
    SLANG_CHECK(third.getLoc() != fourth.getLoc());

    // Reconstruct both the bytes and their positions, including the comment
    // attached to EOF after the final blank line.
    StringBuilder reconstructedTokens;
    auto append = [&](Lexeme lexeme)
    {
        SLANG_CHECK(lexeme.getLoc() == view->getRange().begin + reconstructedTokens.getLength());
        reconstructedTokens.append(lexeme.getPhysicalSpelling());
    };
    for (auto token : tokens.m_tokens)
    {
        for (auto trivia : pool.materializeLeadingTrivia(token))
            append(trivia);
        append(pool.materializeRawToken(token));
        for (auto trivia : pool.materializeTrailingTrivia(token))
            append(trivia);
    }
    SLANG_CHECK(reconstructedTokens.getUnownedSlice() == input);

    const auto& eof = tokens.m_tokens.getLast();
    SLANG_CHECK(pool.materializeLeadingTrivia(eof).getCount() > 0);
    SLANG_CHECK(pool.createEndOfFileAt(eof).tryGetPooledObject() == eof.tryGetPooledObject());

    TokenReader reader(tokens);
    SLANG_CHECK(!reader.advanceIf<CommaToken>());
    SLANG_CHECK(reader.advanceIf<IdentifierToken>().getLoc() == first.getLoc());
    SLANG_CHECK(reader.getCount() == 3);
    while (!reader.isAtEnd())
        reader.advanceToken();
    SLANG_CHECK(bool(reader.advanceIf<EndOfFileToken>()));
    SLANG_CHECK(reader.isAtEnd());
}

SLANG_UNIT_TEST(lexerSubrangeReaderSharesEndOfFile, NoRenderApi)
{
    TokenPool pool;
    const auto rangeEnd = pool.createEndOfFile();
    const auto comma = pool.createToken(
        TokenType::Comma,
        toSlice(","),
        SourceLoc::fromRaw(10),
        TokenFlag::AfterWhitespace);

    // The array of tokens ends with an EOF token of its own. We give that token the
    // spelling `)`, a location, and a flag, so that the last checks of this test can
    // tell it apart from `rangeEnd`, which has an empty spelling, no location, and no flags.
    const auto storedEndOfFile = pool.createToken(
        TokenType::EndOfFile,
        toSlice(")"),
        SourceLoc::fromRaw(11),
        TokenFlag::AtStartOfLine);
    const Token tokens[] = {comma, storedEndOfFile};

    // An empty argument before a comma uses a range with equal start and
    // end pointers. The reader reports the shared EOF at the comma, with
    // the comma's flags.
    TokenReader argument(tokens, tokens, rangeEnd);
    const auto argumentEnd = argument.advanceIf<EndOfFileToken>();
    SLANG_CHECK_ABORT(bool(argumentEnd));
    SLANG_CHECK(argumentEnd.tryGetPooledObject() == rangeEnd.tryGetPooledObject());
    SLANG_CHECK(argumentEnd.getLoc() == comma.getLoc());
    SLANG_CHECK(argumentEnd.getFlags() == comma.getFlags());
    SLANG_CHECK(argumentEnd.getLogicalSpellingLength() == 0);
    SLANG_CHECK(argument.peekToken().tryGetPooledObject() == rangeEnd.tryGetPooledObject());

    // The two-argument overload copies the spelling from the excluded comma.
    TokenReader spellingReader(tokens, tokens);
    SLANG_CHECK(spellingReader.peekToken().getLogicalSpelling() == ",");

    // A reader that reaches an EOF already in the array returns that token
    // with its original spelling, location, and flags.
    TokenReader replacement(tokens, tokens + 1, rangeEnd);
    SLANG_CHECK(bool(replacement.advanceIf<CommaToken>()));
    SLANG_CHECK(
        replacement.peekToken().tryGetPooledObject() == storedEndOfFile.tryGetPooledObject());
    SLANG_CHECK(replacement.peekToken().getLoc() == storedEndOfFile.getLoc());
    SLANG_CHECK(replacement.peekToken().getFlags() == storedEndOfFile.getFlags());
    SLANG_CHECK(replacement.peekToken().getLogicalSpelling() == ")");
}

SLANG_UNIT_TEST(lexerPreservesDirectiveNewlineOrder, NoRenderApi)
{
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    const auto input = toSlice("\n  first /* comment\ncontinues */\r\n\n  second\\\n_part\n");
    auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), input);
    auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer lexer;
    lexer.initialize(view, &sink, nullptr, &pool);

    // A newline within a comment and an escaped newline within an identifier are part
    // of those lexemes. For each of the other newlines, the lexer returns an
    // `EndOfDirective` token, whether the newline is in the leading trivia or in the
    // trailing trivia of a token. The lexer returns all of the tokens in input order,
    // so the location of each token is greater than the location of the one before it.
    struct Expected
    {
        TokenType kind;
        const char* logicalSpelling;
    };
    const Expected expected[] = {
        {TokenType::EndOfDirective, ""},
        {TokenType::Identifier, "first"},
        {TokenType::EndOfDirective, ""},
        {TokenType::EndOfDirective, ""},
        {TokenType::Identifier, "second_part"},
        {TokenType::EndOfDirective, ""},
        {TokenType::EndOfFile, ""},
    };
    auto prevLoc = SourceLoc();
    for (auto item : expected)
    {
        auto token = lexer.readTokenWithNewlines();
        SLANG_CHECK(token.getTypeTag() == item.kind);
        SLANG_CHECK(token.getLogicalSpelling() == item.logicalSpelling);
        SLANG_CHECK(token.getLoc() > prevLoc);
        prevLoc = token.getLoc();

        if (token.getLogicalSpelling() == "first")
        {
            StringBuilder trailing;
            for (auto trivia : pool.materializeTrailingTrivia(token))
                trailing.append(trivia.getPhysicalSpelling());
            SLANG_CHECK(trailing.getUnownedSlice() == " /* comment\ncontinues */\r\n");
        }
    }
}

SLANG_UNIT_TEST(lexerReturnsEndOfDirectiveTokensForNewLineSpellings, NoRenderApi)
{
    // This test checks three properties of the `EndOfDirective` tokens that the lexer
    // returns, for several spellings of a `NewLine` trivia lexeme:
    //
    // - All of the tokens share one `TokenObj`, which has an empty spelling and no trivia.
    // - Each token has the location of its `NewLine` trivia lexeme, and its flags describe
    //   what precedes that lexeme.
    // - The bytes before and after a raw token are the spellings of its `NewLine` trivia lexemes.

    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);

    // The documentation of `TokenPool::createEndOfDirective` says that all of the tokens
    // that it creates in one pool share one `TokenObj`. We create one of those tokens here,
    // and compare its `TokenObj` with that of each `EndOfDirective` token that the lexer returns.
    const auto sharedEndOfDirectiveObject =
        pool.createEndOfDirective(SourceLoc(), 0).tryGetPooledObject();
    SLANG_CHECK_ABORT(sharedEndOfDirectiveObject);

    // The input for each case is an identifier with the same bytes before and after it,
    // which the lexer reads as one `NewLine` trivia lexeme each time. The fields `physical`
    // and `logical` are the two spellings that we expect of that lexeme. They differ in the
    // last case, because the lexer makes an escaped newline part of the physical spelling
    // of the lexeme that follows it.
    struct NewLineSpelling
    {
        const char* physical;
        const char* logical;
    };
    const NewLineSpelling newLineSpellings[] = {
        {"\n", "\n"},
        {"\r", "\r"},
        {"\r\n", "\r\n"},
        {"\n\r", "\n\r"},
        {"\\\n\n", "\n"},
    };
    for (auto newLineSpelling : newLineSpellings)
    {
        const UnownedStringSlice physical(newLineSpelling.physical);
        const auto identifierSpelling = toSlice("x");
        StringBuilder input;
        input.append(physical);
        input.append(identifierSpelling);
        input.append(physical);
        auto file =
            sources.createSourceFileWithString(PathInfo::makeUnknown(), input.getUnownedSlice());
        auto view = sources.createSourceView(file, nullptr, SourceLoc());
        Lexer lexer;
        lexer.initialize(view, nullptr, nullptr, &pool);

        const auto firstEndOfDirective = lexer.readTokenWithNewlines();
        const auto identifier = lexer.readTokenWithNewlines();
        const auto secondEndOfDirective = lexer.readTokenWithNewlines();
        SLANG_CHECK(identifier.is<IdentifierToken>());
        SLANG_CHECK(lexer.readTokenWithNewlines().is<EndOfFileToken>());

        // Each `EndOfDirective` token has the shared `TokenObj`. The spelling of the token
        // is empty, so the spelling range of the token starts and ends at the location
        // of the token.
        const Token endOfDirectiveTokens[] = {firstEndOfDirective, secondEndOfDirective};
        for (auto token : endOfDirectiveTokens)
        {
            SLANG_CHECK(token.is<EndOfDirectiveToken>());
            SLANG_CHECK(token.tryGetPooledObject() == sharedEndOfDirectiveObject);
            SLANG_CHECK(token.getSpellingRange().begin == token.getLoc());
            SLANG_CHECK(token.getSpellingRange().end == token.getLoc());
            SLANG_CHECK(token.getPhysicalSpellingLength() == 0);
            SLANG_CHECK(token.getLogicalSpellingLength() == 0);
            SLANG_CHECK(pool.materializeLeadingTrivia(token).getCount() == 0);
            SLANG_CHECK(pool.materializeTrailingTrivia(token).getCount() == 0);
        }

        // The location of each `EndOfDirective` token is the location of the first byte
        // of its `NewLine` trivia lexeme. The flags of each token describe what precedes
        // that lexeme. The lexer treats the start of the input as the start of a line after
        // whitespace, and the second `NewLine` trivia lexeme directly follows the identifier.
        const auto secondNewLineOffset = physical.getLength() + identifierSpelling.getLength();
        const auto flagsAtStartOfInput = TokenFlag::AtStartOfLine | TokenFlag::AfterWhitespace;
        SLANG_CHECK(firstEndOfDirective.getLoc() == view->getRange().begin);
        SLANG_CHECK(secondEndOfDirective.getLoc() == view->getRange().begin + secondNewLineOffset);
        SLANG_CHECK(firstEndOfDirective.getFlags() == flagsAtStartOfInput);
        SLANG_CHECK(secondEndOfDirective.getFlags() == 0);

        // The leading trivia and the trailing trivia of the identifier each consist of
        // one `NewLine` trivia lexeme, whose physical spelling is all of the bytes that
        // the input has on that side of the identifier.
        const TriviaList triviaLists[] = {
            pool.materializeLeadingTrivia(identifier),
            pool.materializeTrailingTrivia(identifier)};
        for (auto triviaList : triviaLists)
        {
            SLANG_CHECK(triviaList.getCount() == 1);
            for (auto trivia : triviaList)
            {
                SLANG_CHECK(trivia.is<NewLineTrivia>());
                SLANG_CHECK(trivia.getPhysicalSpelling() == physical);
                SLANG_CHECK(trivia.getLogicalSpelling() == newLineSpelling.logical);
            }
        }
    }
}

SLANG_UNIT_TEST(lexerSourceRangesMatchPooledTrivia, NoRenderApi)
{
    // Both token readers should describe the same input bytes and locations.
    // The input places line splices in a token, a comment, and a newline so we
    // exercise both physical and logical spellings when reconstructing trivia.
    NamePool names;
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    const auto input = toSlice("\n  val\\\nue /\\\n* gap\n */\r\n\n>\\\n>\\\n\n\t// end");
    const auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), input);
    const auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer pooled;
    pooled.initialize(view, &sink, &names, &pool);
    Lexer source;
    source.initialize(view, &sink, &names, &pool);

    auto checkTrivia = [](TriviaList actual, TriviaList expected)
    {
        SLANG_CHECK_ABORT(actual.getCount() == expected.getCount());
        auto actualCursor = actual.begin();
        for (auto expectedPiece : expected)
        {
            auto actualPiece = *actualCursor;
            SLANG_CHECK(actualPiece.getLoc() == expectedPiece.getLoc());
            SLANG_CHECK(actualPiece.getTypeTag() == expectedPiece.getTypeTag());
            SLANG_CHECK(actualPiece.getPhysicalSpelling() == expectedPiece.getPhysicalSpelling());
            SLANG_CHECK(actualPiece.getLogicalSpelling() == expectedPiece.getLogicalSpelling());
            ++actualCursor;
        }
    };

    for (;;)
    {
        auto expected = pooled.readToken();
        auto actual = source.readTokenWithNewlines();
        // The newline delimiters are additional tokens. We compare the raw
        // tokens because their attached trivia still includes those newlines.
        while (actual.is<EndOfDirectiveToken>())
            actual = source.readTokenWithNewlines();
        SLANG_CHECK(actual.getTypeTag() == expected.getTypeTag());
        SLANG_CHECK(actual.getName() == expected.getName());
        SLANG_CHECK(actual.getLoc() == expected.getLoc());
        SLANG_CHECK(actual.getFlags() == expected.getFlags());
        SLANG_CHECK(actual.getPhysicalSpelling() == expected.getPhysicalSpelling());
        SLANG_CHECK(actual.getLogicalSpelling() == expected.getLogicalSpelling());
        checkTrivia(pool.materializeLeadingTrivia(actual), pool.materializeLeadingTrivia(expected));
        checkTrivia(
            pool.materializeTrailingTrivia(actual),
            pool.materializeTrailingTrivia(expected));
        if (expected.is<EndOfFileToken>())
            break;
    }
    SLANG_CHECK(sink.getErrorCount() == 0);
}

SLANG_UNIT_TEST(lexerSourceRangesSurviveNewBlocks, NoRenderApi)
{
    // We fill two blocks and start a third. We then check that the first and
    // last tokens in the first block still describe their original bytes and
    // that the first token in the third block describes its own bytes.
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    StringBuilder input;
    const auto line = toSlice("x /* trail */\n");
    constexpr UInt tokenCount = 2 * SourceTokenBlock::kCapacity + 1;
    for (UInt i = 0; i < tokenCount; ++i)
        input.append(line);

    const auto file =
        sources.createSourceFileWithString(PathInfo::makeUnknown(), input.produceString());
    const auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer lexer;
    lexer.initialize(view, &sink, nullptr, &pool);
    TokenList tokens;
    for (UInt i = 0; i < tokenCount; ++i)
    {
        tokens.add(lexer.readTokenWithNewlines());
        SLANG_CHECK(lexer.readTokenWithNewlines().is<EndOfDirectiveToken>());
    }
    SLANG_CHECK(lexer.readTokenWithNewlines().is<EndOfFileToken>());

    for (const UInt i : {UInt(0), SourceTokenBlock::kCapacity - 1, tokenCount - 1})
    {
        const auto token = tokens.m_tokens[i];
        SLANG_CHECK(token.getLoc() == view->getRange().begin + Index(i) * line.getLength());
        SLANG_CHECK(token.getLogicalSpelling() == "x");
        SLANG_CHECK(pool.materializeLeadingTrivia(token).getCount() == 0);
        StringBuilder trailing;
        for (auto piece : pool.materializeTrailingTrivia(token))
            trailing.append(piece.getPhysicalSpelling());
        SLANG_CHECK(trailing.getUnownedSlice() == " /* trail */\n");
    }
    SLANG_CHECK(sink.getErrorCount() == 0);
}

SLANG_UNIT_TEST(lexerSourceRangesRetainSpelling, NoRenderApi)
{
    // After the source manager goes away, the token pool must still furnish
    // the input bytes, the separately stored logical spelling, and trivia.
    NamePool names;
    TokenPool pool;
    Token token;
    {
        SourceManager sources;
        sources.initialize(nullptr, nullptr);
        const String input("/* before */ va\\\nlue /* after */");
        const auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), input);
        const auto view = sources.createSourceView(file, nullptr, SourceLoc());
        DiagnosticSink sink(&sources, nullptr);
        Lexer lexer;
        lexer.initialize(view, &sink, &names, &pool);
        token = lexer.readTokenWithNewlines();
        SLANG_CHECK(lexer.readTokenWithNewlines().is<EndOfFileToken>());
        SLANG_CHECK(sink.getErrorCount() == 0);
    }

    SLANG_CHECK(token.is<IdentifierToken>());
    SLANG_CHECK(token.getPhysicalSpelling() == "va\\\nlue");
    SLANG_CHECK(token.getLogicalSpelling() == "value");
    SLANG_CHECK(token.getName() == names.getName(toSlice("value")));
    const auto leading = pool.materializeLeadingTrivia(token);
    const auto trailing = pool.materializeTrailingTrivia(token);
    SLANG_CHECK_ABORT(leading.getCount() == 2);
    SLANG_CHECK_ABORT(trailing.getCount() == 2);
    SLANG_CHECK((*leading.begin()).getLogicalSpelling() == "/* before */");
    auto trailingComment = trailing.begin();
    ++trailingComment;
    SLANG_CHECK((*trailingComment).getLogicalSpelling() == "/* after */");
}

SLANG_UNIT_TEST(lexerSourceRangesRetainNames, NoRenderApi)
{
    // Both a name that existed before the scan and a name added during it must
    // remain valid after the lexer and the original `NamePool` go away.
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    const auto file =
        sources.createSourceFileWithString(PathInfo::makeUnknown(), toSlice("known newName"));
    const auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);

    Token knownToken;
    Token newToken;
    RefPtr<Name> knownName;
    RefPtr<Name> newName;
    {
        NamePool names;
        knownName = names.getName(toSlice("known"));

        Lexer lexer;
        lexer.initialize(view, &sink, &names, &pool);
        knownToken = lexer.readTokenWithNewlines();
        newToken = lexer.readTokenWithNewlines();
        SLANG_CHECK(knownToken.getName() == knownName.get());
        newName = newToken.getName();
        SLANG_CHECK_ABORT(newName.get());
    }

    // Each local reference keeps its name alive for the ownership check. After
    // we release both references, only the token pool can keep the names alive.
    SLANG_CHECK_ABORT(!knownName->isUniquelyReferenced());
    SLANG_CHECK_ABORT(!newName->isUniquelyReferenced());
    knownName.setNull();
    newName.setNull();

    SLANG_CHECK(getUnownedStringSliceText(knownToken.getName()) == "known");
    SLANG_CHECK(getUnownedStringSliceText(newToken.getName()) == "newName");
    SLANG_CHECK(sink.getErrorCount() == 0);
}

SLANG_UNIT_TEST(lexerKeepsTokensFromBorrowedInput, NoRenderApi)
{
    // An owning reference to an `UnownedRawBlob` would leave its bytes with
    // the caller. We check that `SourceFile` makes a copy before we reuse the
    // original bytes.
    TokenPool pool;
    char input[] = "x /* note */";
    Token token;
    {
        SourceManager sources;
        sources.initialize(nullptr, nullptr);
        const auto contents = UnownedRawBlob::create(input, sizeof(input) - 1);
        const auto file = sources.createSourceFileWithBlob(PathInfo::makeUnknown(), contents);
        SLANG_CHECK_ABORT(file->getContent().begin() != input);
        const auto view = sources.createSourceView(file, nullptr, SourceLoc());
        Lexer lexer;
        lexer.initialize(view, nullptr, nullptr, &pool);
        token = lexer.readTokenWithNewlines();
    }

    // The caller can reuse its input after the source manager and lexer go away.
    for (auto& byte : input)
        byte = '?';

    SLANG_CHECK(token.getPhysicalSpelling() == "x");
    StringBuilder trivia;
    for (auto piece : pool.materializeTrailingTrivia(token))
        trivia.append(piece.getPhysicalSpelling());
    SLANG_CHECK(trivia.getUnownedSlice() == " /* note */");
}

SLANG_UNIT_TEST(lexerDecodesIndexedIntegerSpellings, NoRenderApi)
{
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    // Only six bytes belong to the source. The next byte happens to be a
    // hexadecimal digit, so reading past the spelling would change the value.
    const char input[] = {'0', ' ', '0', 'x', '2', 'a', 'f', '\0'};
    constexpr size_t sourceSize = sizeof(input) - 2;
    ScopedAllocation storage;
    const auto bytes = static_cast<const char*>(storage.set(input, sizeof(input)));
    SLANG_CHECK_ABORT(bytes);
    storage.setSizeInBytes(sourceSize);
    const auto contents = RawBlob::moveCreate(storage);
    const auto file = sources.createSourceFileWithBlob(PathInfo::makeUnknown(), contents);
    const auto view = sources.createSourceView(file, nullptr, SourceLoc());
    Lexer lexer;
    lexer.initialize(view, nullptr, nullptr, &pool);

    const auto zero = lexer.readTokenWithNewlines();
    const auto hexadecimal = lexer.readTokenWithNewlines();
    SLANG_CHECK_ABORT(zero.is<IntegerLiteralToken>());
    SLANG_CHECK_ABORT(hexadecimal.is<IntegerLiteralToken>());
    SLANG_CHECK(zero.getLogicalSpelling().begin() == bytes);
    SLANG_CHECK(hexadecimal.getLogicalSpelling().end() == bytes + sourceSize);

    UnownedStringSlice suffix;
    bool isDecimal;
    SLANG_CHECK(getIntegerLiteralValue(zero, nullptr, &suffix, &isDecimal) == 0);
    SLANG_CHECK(isDecimal);
    SLANG_CHECK(suffix.getLength() == 0);
    SLANG_CHECK(getIntegerLiteralValue(hexadecimal, nullptr, &suffix, &isDecimal) == 42);
    SLANG_CHECK(!isDecimal);
    SLANG_CHECK(suffix.getLength() == 0);
}

SLANG_UNIT_TEST(lexerSplitSplicedRightShift, NoRenderApi)
{
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), toSlice(" >\\\n> "));
    auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer lexer;
    lexer.initialize(view, &sink, nullptr, &pool);

    auto rightShift = lexer.readTokenWithNewlines().as<OpRshToken>();
    SLANG_CHECK_ABORT(bool(rightShift));
    auto second = pool.splitRightShift(rightShift);
    SLANG_CHECK(second.is<OpGreaterToken>());
    SLANG_CHECK(second.getLogicalSpelling() == ">");
    SLANG_CHECK(second.getLoc() == view->getRange().begin + 4);
    SLANG_CHECK(second.getFlags() == rightShift.getFlags());
    SLANG_CHECK(pool.materializeLeadingTrivia(second).getCount() == 0);
    const auto trailing = pool.materializeTrailingTrivia(second);
    SLANG_CHECK(trailing.getCount() == 1);
    for (auto trivia : trailing)
        SLANG_CHECK(trivia.getLoc() == view->getRange().begin + 5);
}

/// A splice before punctuation contributes to its physical range.
SLANG_UNIT_TEST(lexerKeepsLeadingSpliceInSpellingRange, NoRenderApi)
{
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);
    const auto input = toSlice(" \\\n+");
    auto file = sources.createSourceFileWithString(PathInfo::makeUnknown(), input);
    auto view = sources.createSourceView(file, nullptr, SourceLoc());
    DiagnosticSink sink(&sources, nullptr);
    Lexer lexer;
    lexer.initialize(view, &sink, nullptr, &pool);

    auto token = lexer.readToken();
    SLANG_CHECK(token.is<OpAddToken>());
    SLANG_CHECK(token.getPhysicalSpelling() == "\\\n+");
    SLANG_CHECK(token.getLogicalSpelling() == "+");
    SLANG_CHECK(token.getSpellingRange().begin == view->getRange().begin + 1);
    SLANG_CHECK(token.getSpellingRange().end == view->getRange().end);
    SLANG_CHECK(sink.getErrorCount() == 0);
}
