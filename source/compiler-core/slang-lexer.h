#ifndef SLANG_LEXER_H
#define SLANG_LEXER_H

// `Lexer` scans source text into lexemes or groups them into tokens with trivia.
// `TokenReader` provides lookahead over tokens that have already been collected.
// It can report EOF at the end of a subrange, such as one macro argument.

#include "core/slang-basic.h"
#include "slang-diagnostic-sink.h"

namespace Slang
{
struct NamePool;

/// A sequence of lexemes, with EOF as its last element when read from a lexer.
using LexemeList = List<Lexeme>;

/// A sequence of tokens whose last entry is EOF. Iteration excludes that entry.
struct TokenList
{
    const Token* begin() const;
    const Token* end() const;

    SLANG_FORCE_INLINE void add(const Token& token) { m_tokens.add(token); }

    List<Token> m_tokens;
};

struct TokenSpan
{
    TokenSpan();
    TokenSpan(TokenList const& tokenList)
        : m_begin(tokenList.begin()), m_end(tokenList.end())
    {
    }

    const Token* begin() const { return m_begin; }
    const Token* end() const { return m_end; }

    int getCount() { return (int)(m_end - m_begin); }

    const Token* m_begin;
    const Token* m_end;
};

/// A reader over a token array that repeats EOF when it reaches the end.
struct TokenReader
{
    /// Constructs an empty reader that reports EOF.
    TokenReader();

    /// Reads a span, or reports EOF for a default-constructed span.
    explicit TokenReader(TokenSpan const& tokens)
        : TokenReader(tokens.begin(), tokens.end())
    {
    }
    explicit TokenReader(TokenList const& tokens)
        : TokenReader(tokens.begin(), tokens.end())
    {
    }

    /// Reads up to, but does not consume, the token at `end`.
    ///
    /// Both pointers are null for an empty span without storage. Otherwise they refer to
    /// entries in the same array, and the reader reports EOF with the spelling, location,
    /// and flags of the entry at `end`.
    TokenReader(Token const* begin, Token const* end);

    /// Reads tokens in `[begin, end)` and returns EOF once it reaches `end`.
    ///
    /// Both pointers must be non-null and refer to entries in the same array,
    /// with `begin <= end`. The array must remain valid while the reader uses it.
    /// If `*end` is EOF, the reader returns that occurrence.
    ///
    /// For any other `*end`, the reader copies `sharedEndOfFile` and supplies
    /// the location and flags of `*end`. The shared record must have no
    /// spelling, name, or trivia. It must belong to the same pool as `*end`
    /// so that both tokens borrow storage with the same lifetime.
    ///
    /// Callers use this overload when they only need the location and flags
    /// of an excluded non-EOF token.
    TokenReader(Token const* begin, Token const* end, EndOfFileToken const& sharedEndOfFile);

    struct ParsingCursor
    {
        bool operator==(const ParsingCursor& rhs) const
        {
            return tokenReaderCursor == rhs.tokenReaderCursor;
        }
        bool operator!=(const ParsingCursor& rhs) const { return !(*this == rhs); }

        bool isValid() const { return tokenReaderCursor != nullptr; }

        Token nextToken;
        const Token* tokenReaderCursor = nullptr;
    };
    ParsingCursor getCursor()
    {
        ParsingCursor rs;
        rs.nextToken = m_nextToken;
        rs.tokenReaderCursor = m_cursor;
        return rs;
    }
    void setCursor(ParsingCursor cursor)
    {
        m_cursor = cursor.tokenReaderCursor;
        m_nextToken = cursor.nextToken;
    }
    bool isAtCursor(const ParsingCursor& cursor) const
    {
        return cursor.tokenReaderCursor == m_cursor;
    }
    bool isAtEnd() const { return m_cursor == m_end; }
    const Token& peekToken() const;
    TokenType peekTokenType() const;
    SourceLoc peekLoc() const;

    Token advanceToken();

    /// Consumes and returns a token of type `T`.
    ///
    /// Returns an empty value without advancing on a mismatch. At the end, a
    /// successful match returns EOF and leaves the reader at the same position.
    template<typename T>
    T advanceIf()
    {
        auto token = peekToken().as<T>();
        if (token)
            advanceToken();
        return token;
    }

    /// Replaces the current token without advancing past its array entry.
    void replaceLookaheadToken(Token token)
    {
        SLANG_RELEASE_ASSERT(!isAtEnd());
        SLANG_RELEASE_ASSERT(token);
        m_nextToken = token;
    }

    int getCount() { return m_cursor ? int(m_end - m_cursor) : 0; }

    const Token* m_cursor = nullptr;
    const Token* m_end = nullptr;

private:
    Token m_nextToken;
    Token m_endOfFile;

    /// Update the lookahead token in `m_nextToken` to reflect the cursor state
    void _updateLookaheadToken();
};

typedef unsigned int LexerFlags;
enum
{
    kLexerFlag_SuppressDiagnostics = 1
                                     << 2, ///< Suppress errors about invalid/unsupported characters
};

/// Scans a source view as lexemes, tokens with trivia, or tokens with newline delimiters.
///
/// Use one of these views for the duration of a scan.
struct Lexer
{
    /// Begins scanning `sourceView`.
    ///
    /// The view and token pool must remain alive during scanning. Returned
    /// lexemes and tokens borrow their storage from the token pool. A supplied
    /// `namePool` must remain alive during the scan. It provides interned names
    /// for identifiers and completion requests.
    void initialize(
        SourceView* sourceView,
        DiagnosticSink* sink,
        NamePool* namePool,
        TokenPool* tokenPool);

    /// Estimates the spelling extent for a diagnostic underline.
    ///
    /// Returns a slice of `in`, or an empty slice if the first lexeme is invalid
    /// or has empty spelling. The diagnostic renderer supplies the line from the column of
    /// interest to the end of the line.
    static UnownedStringSlice sourceLocationLexer(const UnownedStringSlice& in);

    /// Reads one raw token or trivia lexeme, including EOF.
    ///
    /// The physical spelling includes any escaped newlines consumed during the read.
    Lexeme readLexeme();

    /// Reads a token with its leading and trailing trivia.
    ///
    /// Trailing trivia stops at the next raw lexeme or just after the first
    /// unescaped newline outside a comment. Remaining trivia leads the next
    /// token, which can be EOF.
    Token readToken();

    /// Read the next token, or the `EndOfDirective` token for a newline that precedes it.
    ///
    /// Successive calls return one `EndOfDirective` token for each `NewLine` trivia lexeme of the
    /// input, at the position of that lexeme among the raw tokens. The lexer reads a newline as a
    /// `NewLine` trivia lexeme unless the newline is escaped or is part of another lexeme, such as
    /// a block comment or a raw string literal. For a raw token, a call returns a token with the
    /// same trivia as the token that `readToken()` returns for it.
    ///
    /// The physical spellings and the trivia of the tokens that those calls return account for
    /// each byte of the input exactly once. A `NewLine` trivia lexeme is in the trivia of a raw
    /// token, so the `EndOfDirective` token for that lexeme has an empty spelling and no trivia.
    /// The `NewLine` trivia lexeme is the last lexeme in the trailing trivia of the preceding raw
    /// token when it is the first `NewLine` trivia lexeme after that raw token, and is otherwise
    /// in the leading trivia of the following raw token.
    ///
    /// An `EndOfDirective` token has the location of its `NewLine` trivia lexeme. Its flags
    /// describe what precedes that lexeme, as the flags of any other token describe what precedes
    /// that token.
    ///
    /// For raw tokens, including EOF, the lexer records byte ranges in the input
    /// view. Token accessors can read the spellings directly. To read individual
    /// trivia lexemes, callers use the owning pool's trivia materialization methods.
    ///
    /// Use this method for the entire scan. It keeps a pending marker and
    /// the start of the next token's leading trivia between calls.
    Token readTokenWithNewlines();

    /// Reads the remaining tokens with trivia, including EOF.
    TokenList readAllTokens();

    /// Reads the remaining raw tokens and trivia, including EOF.
    LexemeList readAllLexemes();

    /// Reads the remaining raw tokens and comments, including EOF.
    LexemeList readAllMarkupLexemes();

    TokenPool* getTokenPool() const { return m_tokenPool; }

    /// Get the diagnostic sink, taking into account flags. Will return null if suppressing
    /// diagnostics.
    DiagnosticSink* getDiagnosticSink()
    {
        return ((m_lexerFlags & kLexerFlag_SuppressDiagnostics) == 0) ? m_sink : nullptr;
    }

    SourceLoc findNextLineEnd(SourceLoc from, UInt& lineCount) const;

    SourceView* m_sourceView;
    DiagnosticSink* m_sink;
    NamePool* m_namePool;

    char const* m_cursor;

    char const* m_begin;
    char const* m_end;

    /// The starting sourceLoc (same as first location of SourceView)
    SourceLoc m_startLoc;

    TokenFlags m_tokenFlags;
    LexerFlags m_lexerFlags;

    bool m_hasLineSplice = false;

private:
    friend class TokenPool;

    /// Determines how `_readLexeme` handles trivia at the cursor.
    enum class LexemeReadMode
    {
        /// Reads the next lexeme, including trivia.
        Any,
        /// Reads trivia when present. Otherwise returns an empty lexeme without advancing.
        Trivia,
        /// Reads a raw token after the caller has consumed any preceding trivia.
        RawToken,
    };

    Lexeme _readLexeme(LexemeReadMode mode);
    /// Interns the lexemes in a range of previously scanned trivia.
    ///
    /// Requires a slice containing only complete trivia lexemes. `loc` is
    /// the location at `spelling.begin()`. The scan returns pointers to
    /// interned lexeme records in input order with diagnostics disabled.
    static List<const LexemeObj*> readTriviaRange(
        TokenPool* pool,
        UnownedStringSlice spelling,
        SourceLoc loc);

    /// Sets the whitespace flags that apply after consuming trivia of `kind`.
    void _updateTriviaFlags(TokenType kind);

    /// Consumes one item of trivia and updates the flags without constructing a lexeme.
    ///
    /// Returns `TokenType::Unknown` if the cursor is already at a raw token or EOF.
    TokenType _scanSourceTrivia();

    /// Returns the delimiter for the newline that ends at the cursor.
    ///
    /// Requires that `start` points to the first byte consumed for that newline,
    /// including any preceding line splices. `flags` describes the whitespace
    /// context before the lexer consumed the newline. `m_hasLineSplice` is
    /// true if those bytes include a line splice.
    Token _makeSourceDirectiveEnd(const char* start, TokenFlags flags);

    /// Removes escaped newlines from `physical`.
    ///
    /// The result borrows lexer storage and expires at the next call to
    /// `_getLogicalSpelling` or `initialize`.
    UnownedStringSlice _getLogicalSpelling(UnownedStringSlice physical);

    TokenPool* m_tokenPool = nullptr;
    List<const LexemeObj*> m_leadingTrivia;
    List<const LexemeObj*> m_trailingTrivia;
    List<char> m_logicalSpellingScratch;

    // The lexer leaves the start of the next token's leading trivia fixed
    // across calls that return delimiters within that trivia.
    const char* m_sourceLeadingStart = nullptr;

    // To report a trailing newline after its raw token, we remember where
    // the newline began and the flags from before it was consumed.
    const char* m_pendingTrailingNewline = nullptr;
    TokenFlags m_pendingTrailingNewlineFlags = 0;
    bool m_retainedSource = false;
    // True when the trailing trivia scan already found the next raw token or EOF.
    bool m_sourceCursorAtRawToken = false;
    SourceTokenBlock* m_sourceBlock = nullptr;
    UInt m_nextSourceSlot = SourceTokenBlock::kCapacity;
};


// Helper routines for extracting values from tokens
String getStringLiteralTokenValue(Token const& token, DiagnosticSink* sink);
String getFileNameTokenValue(Token const& token);

// Note about integer literal values. This is the underlying storage type, but
// integer literals are reinterpreted as unsigned when necessary, based on the
// type expression.
typedef int64_t IntegerLiteralValue;
typedef double FloatingPointLiteralValue;

IntegerLiteralValue getIntegerLiteralValue(
    Token const& token,
    DiagnosticSink* sink,
    UnownedStringSlice* outSuffix = 0,
    bool* outIsDecimalBase = 0,
    bool* outHasOverflowed = 0);


// The suffix type of the literal
enum class FloatingPointLiteralType
{
    // Error: bad mantissa
    BadSignificand,

    // Error: bad suffix
    BadSuffix,

    // 16-bit half-float
    Half,

    // 32-bit float
    Float,

    // 64-bit double
    Double,
};

// Reads a floating point value from a literal token.
//
// outLiteralType signals the literal type, including parsing errors. In case of
// a parsing error, outErrorContent contains the bad part (significand or suffix).
//
// When outIsOutOfRange is true, the return value is either:
// - 0        - underflow (between 0 and denormal min)
// - INFINITY - overflow (above maximum value for the literal type)
//
// When outPrecisionLost is true, the significand was truncated. Reported only
// for hex floats and when outIsOutOfRange is false.
//
// The returned value is rounded according to the suffix as reported by
// outLiteralType.
FloatingPointLiteralValue getFloatingPointLiteralValue(
    Token const& token,
    FloatingPointLiteralType& outLiteralType,
    bool& outIsOutOfRange,
    bool& outPrecisionLost,
    UnownedStringSlice& outErrorContent);

// Returns a positive 32-bit code point in range [0, 0xffffffff] on success or
// -1 on failure. A failure is also diagnosed.
//
// See docs/language-reference/expressions-literal.md for the literal format.
IntegerLiteralValue getCharLiteralValue(Token const& token, DiagnosticSink* sink);

} // namespace Slang

#endif
