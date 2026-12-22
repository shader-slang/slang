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
    SLANG_CHECK(!eof.getLoc().isValid());
    SLANG_CHECK(eof.getPool() == nullptr);
    SLANG_CHECK(eof.getRawToken().is<RawEndOfFile>());
    SLANG_CHECK(reader.advanceIf<EndOfFileToken>().getObject() == eof.getObject());
    SLANG_CHECK(reader.peekToken().getObject() == eof.getObject());

    TokenReader empty;
    SLANG_CHECK(empty.isAtEnd());
    SLANG_CHECK(empty.peekToken().getObject() == eof.getObject());
    SLANG_CHECK(empty.advanceToken().getObject() == eof.getObject());
    SLANG_CHECK(empty.peekToken().getObject() == eof.getObject());
}

SLANG_UNIT_TEST(lexerKeepsBothSpellingsOfRangeBoundary, NoRenderApi)
{
    TokenPool pool;
    const auto loc = SourceLoc::fromRaw(10);
    // A bounded reader can report EOF at an ordinary token that the caller
    // still needs to describe by its spelling.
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
    SLANG_CHECK(first.getRawToken().getObject() != third.getRawToken().getObject());
    SLANG_CHECK(third.getObject() == fourth.getObject());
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
        for (auto trivia : token.getLeadingTrivia())
            append(trivia);
        append(token.getRawToken());
        for (auto trivia : token.getTrailingTrivia())
            append(trivia);
    }
    SLANG_CHECK(reconstructedTokens.getUnownedSlice() == input);

    const auto& eof = tokens.m_tokens.getLast();
    SLANG_CHECK(eof.getLeadingTrivia().getCount() > 0);
    SLANG_CHECK(pool.createEndOfFileAt(eof).getObject() == eof.getObject());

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
    const auto definitionEnd = pool.createToken(
        TokenType::EndOfFile,
        toSlice("\n"),
        SourceLoc::fromRaw(11),
        TokenFlag::AtStartOfLine);
    const Token tokens[] = {comma, definitionEnd};

    // An empty argument before a comma uses a range with equal start and
    // end pointers. The reader reports the shared EOF at the comma, with
    // the comma's flags.
    TokenReader argument(tokens, tokens, rangeEnd);
    const auto argumentEnd = argument.advanceIf<EndOfFileToken>();
    SLANG_CHECK_ABORT(bool(argumentEnd));
    SLANG_CHECK(argumentEnd.getObject() == rangeEnd.getObject());
    SLANG_CHECK(argumentEnd.getLoc() == comma.getLoc());
    SLANG_CHECK(argumentEnd.getFlags() == comma.getFlags());
    SLANG_CHECK(argumentEnd.getLogicalSpellingLength() == 0);
    SLANG_CHECK(argument.peekToken().getObject() == rangeEnd.getObject());

    // The two-argument overload copies the spelling from the excluded comma.
    TokenReader spellingReader(tokens, tokens);
    SLANG_CHECK(spellingReader.peekToken().getLogicalSpelling() == ",");

    // A reader that reaches an EOF already in the array returns that token
    // with its original spelling, location, and flags.
    TokenReader replacement(tokens, tokens + 1, rangeEnd);
    SLANG_CHECK(bool(replacement.advanceIf<CommaToken>()));
    SLANG_CHECK(replacement.peekToken().getObject() == definitionEnd.getObject());
    SLANG_CHECK(replacement.peekToken().getLoc() == definitionEnd.getLoc());
    SLANG_CHECK(replacement.peekToken().getFlags() == definitionEnd.getFlags());
    SLANG_CHECK(replacement.peekToken().getLogicalSpelling() == "\n");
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

    // Newlines within a comment or escaped within an identifier are part of
    // those lexemes. The lexer reports an `EndOfDirective` token for each
    // newline it recognizes as trivia, whether that trivia precedes or follows
    // an identifier.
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
            for (auto trivia : token.getTrailingTrivia())
                trailing.append(trivia.getPhysicalSpelling());
            SLANG_CHECK(trailing.getUnownedSlice() == " /* comment\ncontinues */\r\n");
        }
    }
}

SLANG_UNIT_TEST(lexerSharesZeroWidthEndOfDirectiveTokens, NoRenderApi)
{
    TokenPool pool;
    SourceManager sources;
    sources.initialize(nullptr, nullptr);

    // The lexer reports an `EndOfDirective` token for each newline spelling.
    // The escaped LF in the last case belongs to the following newline's
    // physical spelling, which we recover from the identifier's trivia.
    struct Newline
    {
        const char* physical;
        const char* logical;
    };
    const Newline newlines[] = {
        {"\n", "\n"},
        {"\r", "\r"},
        {"\r\n", "\r\n"},
        {"\n\r", "\n\r"},
        {"\\\n\n", "\n"},
    };
    for (auto newline : newlines)
    {
        const UnownedStringSlice physical(newline.physical);
        StringBuilder input;
        input.append(physical);
        input.append("x");
        input.append(physical);
        auto file =
            sources.createSourceFileWithString(PathInfo::makeUnknown(), input.getUnownedSlice());
        auto view = sources.createSourceView(file, nullptr, SourceLoc());
        Lexer lexer;
        lexer.initialize(view, nullptr, nullptr, &pool);

        const auto before = lexer.readTokenWithNewlines();
        const auto identifier = lexer.readTokenWithNewlines();
        const auto after = lexer.readTokenWithNewlines();
        SLANG_CHECK(identifier.is<IdentifierToken>());
        SLANG_CHECK(lexer.readTokenWithNewlines().is<EndOfFileToken>());

        const auto canonical = pool.createToken(TokenType::EndOfDirective, UnownedStringSlice());

        // Each `EndOfDirective` token is zero-width at the first byte consumed
        // for the newline. The location and flags can vary even when the record
        // is shared.
        const Token endOfDirectiveTokens[] = {before, after};
        for (auto token : endOfDirectiveTokens)
        {
            SLANG_CHECK(token.is<EndOfDirectiveToken>());
            SLANG_CHECK(token.getObject() == canonical.getObject());
            SLANG_CHECK(token.getSpellingRange().begin == token.getLoc());
            SLANG_CHECK(token.getSpellingRange().end == token.getLoc());
            SLANG_CHECK(token.getPhysicalSpellingLength() == 0);
            SLANG_CHECK(token.getLogicalSpellingLength() == 0);
            SLANG_CHECK(token.getLeadingTrivia().getCount() == 0);
            SLANG_CHECK(token.getTrailingTrivia().getCount() == 0);
        }
        SLANG_CHECK(before.getLoc() == view->getRange().begin);
        SLANG_CHECK(after.getLoc() == view->getRange().begin + physical.getLength() + 1);
        SLANG_CHECK(before.getFlags() == (TokenFlag::AtStartOfLine | TokenFlag::AfterWhitespace));
        SLANG_CHECK(after.getFlags() == 0);

        const TriviaList triviaLists[] = {
            identifier.getLeadingTrivia(),
            identifier.getTrailingTrivia()};
        for (auto triviaList : triviaLists)
        {
            SLANG_CHECK(triviaList.getCount() == 1);
            for (auto trivia : triviaList)
            {
                SLANG_CHECK(trivia.is<NewLineTrivia>());
                SLANG_CHECK(trivia.getPhysicalSpelling() == physical);
                SLANG_CHECK(trivia.getLogicalSpelling() == newline.logical);
            }
        }
    }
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

    auto rightShift = lexer.readToken().as<OpRshToken>();
    SLANG_CHECK_ABORT(bool(rightShift));
    auto second = pool.splitRightShift(rightShift);
    SLANG_CHECK(second.is<OpGreaterToken>());
    SLANG_CHECK(second.getLogicalSpelling() == ">");
    SLANG_CHECK(second.getLoc() == view->getRange().begin + 4);
    SLANG_CHECK(second.getFlags() == rightShift.getFlags());
    SLANG_CHECK(second.getLeadingTrivia().getCount() == 0);
    SLANG_CHECK(second.getTrailingTrivia().getCount() == 1);
    for (auto trivia : second.getTrailingTrivia())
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
