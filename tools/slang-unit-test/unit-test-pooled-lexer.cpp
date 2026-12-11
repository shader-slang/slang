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

SLANG_UNIT_TEST(lexerEndOfFileAtBoundaryPreservesBothSpellings, NoRenderApi)
{
    TokenPool pool;
    const auto loc = SourceLoc::fromRaw(10);
    const auto physical = toSlice("\\\n\n");
    const auto logical = toSlice("\n");
    const auto flags = TokenFlag::AtStartOfLine;
    const auto lexeme = pool.createLexeme(TokenType::EndOfDirective, physical, logical, loc, flags);
    const auto delimiter = pool.createToken(lexeme.as<RawToken>());
    const auto eof = pool.createEndOfFileAt(delimiter);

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

SLANG_UNIT_TEST(lexerBoundedReaderUsesSharedEndOfFile, NoRenderApi)
{
    TokenPool pool;
    auto rangeEnd = pool.createEndOfFile();
    auto comma = pool.createToken(
        TokenType::Comma,
        toSlice(","),
        SourceLoc::fromRaw(10),
        TokenFlag::AfterWhitespace);
    auto definitionEnd =
        pool.createToken(TokenType::EndOfFile, toSlice("\n"), SourceLoc::fromRaw(11));
    const Token tokens[] = {comma, definitionEnd};

    // An empty macro argument uses the delimiter's occurrence data.
    TokenReader argument(tokens, tokens, rangeEnd);
    auto end = argument.advanceIf<EndOfFileToken>();
    SLANG_CHECK_ABORT(bool(end));
    SLANG_CHECK(end.getObject() == rangeEnd.getObject());
    SLANG_CHECK(end.getLoc() == comma.getLoc());
    SLANG_CHECK(end.getFlags() == comma.getFlags());
    SLANG_CHECK(argument.peekToken().getObject() == end.getObject());

    TokenReader replacement(tokens, tokens + 1, rangeEnd);
    SLANG_CHECK(bool(replacement.advanceIf<CommaToken>()));
    SLANG_CHECK(replacement.peekToken().getObject() == definitionEnd.getObject());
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

    const auto marker =
        pool.createToken(TokenType::EndOfDirective, UnownedStringSlice()).as<EndOfDirectiveToken>();
    Lexer lexerWithMarker;
    lexerWithMarker.initialize(view, &sink, nullptr, &pool, &marker);

    // Comment newlines and escaped newlines are part of their lexemes.
    // Preprocessing sees the other newlines in input order, even though
    // grouping puts some before a token and others after it.
    struct Expected
    {
        TokenType kind;
        const char* logicalSpelling;
    };
    const Expected expected[] = {
        {TokenType::EndOfDirective, "\n"},
        {TokenType::Identifier, "first"},
        {TokenType::EndOfDirective, "\r\n"},
        {TokenType::EndOfDirective, "\n"},
        {TokenType::Identifier, "second_part"},
        {TokenType::EndOfDirective, "\n"},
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

        auto marked = lexerWithMarker.readTokenWithNewlines();
        SLANG_CHECK(marked.getTypeTag() == item.kind);
        SLANG_CHECK(marked.getLoc() == token.getLoc());
        SLANG_CHECK(marked.getFlags() == token.getFlags());
        if (item.kind == TokenType::EndOfDirective)
        {
            SLANG_CHECK(marked.getObject() == marker.getObject());
        }
        else
        {
            SLANG_CHECK(marked.getObject() == token.getObject());
        }

        if (token.getLogicalSpelling() == "first")
        {
            StringBuilder trailing;
            for (auto trivia : token.getTrailingTrivia())
                trailing.append(trivia.getPhysicalSpelling());
            SLANG_CHECK(trailing.getUnownedSlice() == " /* comment\ncontinues */\r\n");
        }
    }

    lexerWithMarker.initialize(view, &sink, nullptr, &pool);
    SLANG_CHECK(lexerWithMarker.readTokenWithNewlines().getLogicalSpelling() == "\n");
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
