#include "slang-parser.h"

#include "core/slang-semantic-version.h"
#include "core/slang-string-util.h"
#include "slang-hgbc-format.h"
#include "slang/ast/slang-ast-decl.h"
#include "slang/ast/slang-visitor.h"
#include "slang/emission/slang-lookup-spirv.h"
#include "slang/semantic-checking/slang-check-impl.h"
#include "slang/semantic-checking/slang-lookup.h"
#include "slang/slang-compiler.h"
#include "slang/slang-rich-diagnostics.h"

#include <climits>
#include <cmath>
#include <float.h>
#include <limits>
#include <optional>
#include <type_traits>

namespace Slang
{
// pre-declare
static Name* getName(Parser* parser, String const& text);

// Helper class useful to build a list of modifiers.
struct ModifierListBuilder
{
    ModifierListBuilder() { m_next = &m_result; }
    void add(Modifier* modifier)
    {
        // Doesn't handle SharedModifiers
        SLANG_ASSERT(as<SharedModifiers>(modifier) == nullptr);

        // Splice at end
        *m_next = modifier;
        m_next = &modifier->next;
    }
    template<typename T>
    T* find() const
    {
        Modifier* cur = m_result;
        while (cur)
        {
            T* castCur = as<T>(cur);
            if (castCur)
            {
                return castCur;
            }
            cur = cur->next;
        }
        return nullptr;
    }
    template<typename T>
    bool hasType() const
    {
        return find<T>() != nullptr;
    }
    Modifier* getFirst() { return m_result; };

protected:
    Modifier* m_result = nullptr;
    Modifier** m_next;
};

enum Precedence : int
{
    Invalid = -1,
    Comma,
    Assignment,
    TernaryConditional,
    LogicalOr,
    LogicalAnd,
    BitOr,
    BitXor,
    BitAnd,
    EqualityComparison,
    RelationalComparison,
    BitShift,
    Additive,
    Multiplicative,
    Prefix,
    Postfix,
};

enum class ParsingStage
{
    Decl,
    Body,
};

enum class AllowCaseDefaultStatements : bool
{
    Disallow = false,
    Allow = true,
};

struct ParserOptions
{
    bool enableEffectAnnotations = false;

    /// The effective source language whose grammar and builtin scope the parser applies.
    ///
    /// Callers pass the language already resolved for the translation unit. `Unknown` keeps the
    /// parser language-neutral and must not enable any dialect-specific syntax or builtin import.
    SourceLanguage sourceLanguage = SourceLanguage::Unknown;
    bool isInLanguageServer = false;
    bool isCoreModule = false;
    ParsingStage stage = ParsingStage::Body;
    CompilerOptionSet optionSet;
};

// TODO: implement two pass parsing for file reference and struct type recognition

class Parser
{
public:
    NamePool* namePool;
    ASTBuilder* astBuilder;
    SemanticsVisitor* semanticsVisitor = nullptr;

    NamePool* getNamePool() { return namePool; }

    /// Returns the single effective source language used for every dialect-specific parse rule.
    SourceLanguage getSourceLanguage() const { return options.sourceLanguage; }

    int anonymousCounter = 0;

    // Numbers of times we are peeking the same token at `ReadToken` without advancing in
    // recover mode.
    int sameTokenPeekedTimes = 0;

    Scope* outerScope = nullptr;
    Scope* currentLookupScope = nullptr; // Scope where expr lookup should initiate from.
    Scope* currentScope = nullptr; // Scope where new decl definitions should be inserted into.
    ModuleDecl* currentModule = nullptr;

    bool hasSeenCompletionToken = false;
    bool shouldDeferLambdaBodies = false;

    TokenReader tokenReader;
    DiagnosticSink* sink;
    SourceLoc lastErrorLoc;
    ParserOptions options;
    Modifiers* pendingModifiers = nullptr;

    // The container receiving variables from the current HLSL `for` initializer, or null
    // outside an initializer. Declarations in nested containers are excluded.
    ContainerDecl* hlslForLoopInitializerContainer = nullptr;

    // `GetOpLevel` returns `Invalid` for `>`, `>=`, and `>>` while the depth is positive.
    // The parser increments the depth while reading a generic parameter or argument list.
    // `ScopedGenericDepthReset` starts a fresh count inside `()`, `[]`, or `{}`.
    int genericDepth = 0;

    // Is the parser in a "recovering" state?
    // During recovery we don't emit additional errors, until we find
    // a token that we expected, when we exit recovery.
    bool isRecovering = false;

    void FillPosition(SyntaxNode* node) { node->loc = tokenReader.peekLoc(); }

    void resetLookupScope() { currentLookupScope = currentScope; }

    // Push a new scope for the members of `containerDecl` and make it the scope that
    // `containerDecl` owns, replacing any scope the container owned before.
    void PushScope(ContainerDecl* containerDecl)
    {
        pushLookupScope(containerDecl);
        containerDecl->ownedScope = currentScope;
    }

    // Push a new scope that makes the members of `containerDecl` visible to lookup,
    // without replacing the scope that `containerDecl` owns.
    //
    // A namespace gets one such scope per `{ ... }` body, and one more for each qualified
    // declaration that names it, such as `A` in `namespace A::B`. We record all of them in
    // `NamespaceDecl::lexicalScopes`, because the semantic checker attaches the imported
    // namespaces of the same name to each one.
    void pushLookupScope(ContainerDecl* containerDecl)
    {
        Scope* newScope = astBuilder->create<Scope>();
        newScope->containerDecl = containerDecl;
        newScope->parent = currentScope;
        currentScope = newScope;
        if (auto namespaceDecl = as<NamespaceDecl>(containerDecl))
            namespaceDecl->lexicalScopes.add(newScope);
        resetLookupScope();
    }

    void PushScope(Scope* newScope)
    {
        currentScope = newScope;
        resetLookupScope();
    }

    void pushScopeAndSetParent(ContainerDecl* containerDecl)
    {
        containerDecl->parentDecl = currentScope->containerDecl;
        PushScope(containerDecl);
    }

    void PopScope()
    {
        currentScope = currentScope->parent;
        resetLookupScope();
    }

    ParsingStage getStage() { return options.stage; }

    ModuleDecl* getCurrentModuleDecl() { return currentModule; }

    Parser(
        ASTBuilder* inAstBuilder,
        TokenSpan const& _tokens,
        DiagnosticSink* sink,
        Scope* outerScope,
        ParserOptions inOptions)
        : tokenReader(_tokens)
        , astBuilder(inAstBuilder)
        , sink(sink)
        , outerScope(outerScope)
        , options(inOptions)
    {
    }
    Parser(const Parser& other) = default;

    // Session* getSession() { return m_session; }

    Token ReadToken();
    Token readTokenImpl(TokenType type, bool forceSkippingToClosingToken);
    Token ReadToken(TokenType type);
    // Same as `ReadToken`, but force skip to the matching closing token on error.
    Token ReadMatchingToken(TokenType type);
    Token ReadToken(const char* string);

    bool LookAheadToken(TokenType type);
    bool LookAheadToken(const char* string);

    bool LookAheadToken(TokenType type, int offset);
    bool LookAheadToken(const char* string, int offset);

    void parseSourceFile(ContainerDecl* parentDecl);
    // Parse a struct declaration.
    Decl* ParseStruct();

    // Parse a struct declaration into the supplied, newly allocated node.
    //
    // Requires `class` to be the next token for an `HLSLClassDecl`, and `struct` otherwise.
    // Returns the declaration, or a `GenericDecl` containing it when a generic parameter
    // clause is present.
    Decl* ParseStruct(StructDecl* decl);
    Decl* ParseClass();
    Decl* ParseGLSLInterfaceBlock();
    Stmt* ParseStatement(
        Stmt* parentStmt = nullptr,
        AllowCaseDefaultStatements allowCaseDefault = AllowCaseDefaultStatements::Disallow);
    /// Parse the body of a statement such as `if`, a loop, `defer`, or a `catch` handler.
    /// An unbraced body is wrapped in a scoped `BlockStmt`, so it behaves as if it were
    /// enclosed in braces.
    Stmt* parseControlFlowBody(Stmt* parentStmt = nullptr);
    Stmt* parseBlockStatement(
        AllowCaseDefaultStatements allowCaseDefault = AllowCaseDefaultStatements::Disallow);
    // Test whether lookahead is a declaration keyword allowed in statement contexts.
    //
    // Skips modifiers without consuming tokens. Recognizes `struct` in all dialects
    // and `class` in the HLSL dialect.
    bool isLookaheadADeclKeywordAllowedInStmtContexts();
    Stmt* parseLabelStatement();
    DeclStmt* parseVarDeclrStatement(Modifiers modifiers);
    IfStmt* parseIfStatement();
    Stmt* parseIfLetStatement();
    ForStmt* ParseForStatement();
    WhileStmt* ParseWhileStatement();
    DoWhileStmt* ParseDoWhileStatement(Stmt* body);
    /// Parse a condition clause.
    ConditionClause* parseConditionClause();
    /// Parse an expression condition, diagnosing a declaration identified by lookahead.
    ExprConditionClause* parseExprConditionClause(bool startsWithDeclaration);
    /// Parse a condition that declares a variable.
    DeclConditionClause* parseDeclConditionClause();
    /// Determine whether the condition begins with a variable declaration.
    bool doesConditionStartWithDeclaration();
    /// Create a parser for lookahead within the given token span.
    Parser makeConditionLookaheadParser(TokenSpan const& tokens, DiagnosticSink* probeSink);
    /// Enter the statement's condition scope when the dialect allows declarations there.
    void maybePushConditionScope(ScopeStmt* stmt);
    /// Leave the scope entered by `maybePushConditionScope`, if any.
    void popConditionScope(ScopeStmt* stmt);
    CatchStmt* ParseDoCatchStatement(Stmt* body);
    Stmt* ParseDoStatement();
    BreakStmt* ParseBreakStatement();
    ContinueStmt* ParseContinueStatement();
    ReturnStmt* ParseReturnStatement();
    DeferStmt* ParseDeferStatement();
    ThrowStmt* ParseThrowStatement();
    RequireCapabilityStmt* ParseRequireCapabilityStatement();
    ExpressionStmt* ParseExpressionStatement();
    Expr* ParseExpression(Precedence level = Precedence::Comma);

    // Parse an expression that might be used in an initializer or argument context, so we should
    // avoid operator-comma
    inline Expr* ParseInitExpr() { return ParseExpression(Precedence::Assignment); }
    inline Expr* ParseArgExpr() { return ParseExpression(Precedence::Assignment); }

    Expr* ParseLeafExpression();
    ParamDecl* ParseParameter();

    // Parse type expression, no declaration allowed
    Expr* ParseType();

    // Parse type expression, declaration allowed as a side effect
    Expr* ParseTypeAllowDecl();

    // Parse type expression, no declaration allowed
    TypeExp ParseTypeExp();

    // Parse type expression, declaration allowed as a side effect
    TypeExp ParseTypeExpAllowDecl();

    Parser& operator=(const Parser&) = delete;

    // Helper to issue diagnose message that filters out errors for the same token.
    template<typename P, typename... Args>
    void diagnose(P const& pos, DiagnosticInfo const& info, Args const&... args)
    {
        auto loc = getDiagnosticPos(pos);
        if (loc != lastErrorLoc)
        {
            sink->diagnose(pos, info, args...);
            lastErrorLoc = loc;
        }
    }

    // Rich diagnostic overload - filters out duplicate errors for the same location
    template<typename T>
    void diagnose(T const& diagnostic)
    {
        auto loc = diagnostic.location;
        if (loc != lastErrorLoc)
        {
            sink->diagnose(diagnostic);
            lastErrorLoc = loc;
        }
    }
};

/// Set a parser's pending modifiers and restore the previous list when leaving the scope.
struct ScopedPendingModifiers
{
    ScopedPendingModifiers(Parser* parser, Modifiers& modifiers)
        : parser(parser), previousModifiers(parser->pendingModifiers)
    {
        parser->pendingModifiers = &modifiers;
    }

    ~ScopedPendingModifiers() { parser->pendingModifiers = previousModifiers; }

    Parser* parser;
    Modifiers* previousModifiers;
};

/// A guard that saves and resets `genericDepth` while parsing inside `()`, `[]`, or `{}`.
///
/// In `F<values[a > b]>`, `]` must end the subscript before a `>` can close `F`'s argument list.
/// The guard resets `genericDepth` to zero so `GetOpLevel` gives the first `>` comparison
/// precedence. If the subscript contains a generic application, `parseGenericApp` increments
/// the fresh depth for that argument list. The guard restores the saved depth on scope exit, so
/// infix parsing stops at the outer `>` after the subscript.
class ScopedGenericDepthReset
{
public:
    explicit ScopedGenericDepthReset(Parser* parser)
        : m_parser(parser), m_savedDepth(parser->genericDepth)
    {
        m_parser->genericDepth = 0;
    }

    ScopedGenericDepthReset(const ScopedGenericDepthReset&) = delete;
    ScopedGenericDepthReset& operator=(const ScopedGenericDepthReset&) = delete;

    ~ScopedGenericDepthReset() { m_parser->genericDepth = m_savedDepth; }

private:
    Parser* m_parser;
    int m_savedDepth;
};

// Forward Declarations

enum class MatchedTokenType
{
    Parentheses,
    SquareBrackets,
    CurlyBraces,
    File,
};

/// Parse declarations making up the body of `parent`, up to a matching token for `matchType`
static void parseDecls(Parser* parser, ContainerDecl* parent, MatchedTokenType matchType);

/// Parse a body consisting of declarations enclosed in `{}`, as the children of `parent`.
static void parseDeclBody(Parser* parser, ContainerDecl* parent);

static Decl* parseEnumDecl(Parser* parser);

static Modifiers _parseOptSemantics(Parser* parser);

static void _parseOptSemantics(Parser* parser, Decl* decl);

static DeclBase* ParseDecl(Parser* parser, ContainerDecl* containerDecl);

static Decl* ParseSingleDecl(Parser* parser, ContainerDecl* containerDecl);

static void CompleteDecl(
    Parser* parser,
    Decl* decl,
    ContainerDecl* containerDecl,
    Modifiers modifiers,
    Scope* modifierScope);

static void parseModernParamList(Parser* parser, CallableDecl* decl);

static TokenType peekTokenType(Parser* parser);

static Expr* _parseGenericArg(Parser* parser);

static Expr* parsePrefixExpr(Parser* parser);

static NodeBase* parseFirstExpr(Parser* parser, void* userData);
static NodeBase* parseLastExpr(Parser* parser, void* userData);
static NodeBase* parseTrimFirstExpr(Parser* parser, void* userData);
static NodeBase* parseTrimLastExpr(Parser* parser, void* userData);
static NodeBase* parseShapeConcatExpr(Parser* parser, void* userData);
static NodeBase* parseShapePermuteExpr(Parser* parser, void* userData);
static NodeBase* parseShapeSwapExpr(Parser* parser, void* userData);
static NodeBase* parseShapeReduceExpr(Parser* parser, void* userData);

//

static void Unexpected(Parser* parser)
{
    // Don't emit "unexpected token" errors if we are in recovering mode
    if (!parser->isRecovering)
    {
        parser->diagnose(Diagnostics::UnexpectedToken{
            .tokenType = TokenTypeToString(parser->tokenReader.peekTokenType()),
            .location = parser->tokenReader.peekLoc()});

        // Switch into recovery mode, to suppress additional errors
        parser->isRecovering = true;
    }
}

static void Unexpected(Parser* parser, char const* expected)
{
    // Don't emit "unexpected token" errors if we are in recovering mode
    if (!parser->isRecovering)
    {
        parser->sink->diagnose(Diagnostics::UnexpectedTokenExpectedTokenName{
            .actualToken = TokenTypeToString(parser->tokenReader.peekTokenType()),
            .expectedTokenName = expected,
            .location = parser->tokenReader.peekLoc()});

        // Switch into recovery mode, to suppress additional errors
        parser->isRecovering = true;
    }
}

static void Unexpected(Parser* parser, TokenType expected)
{
    // Don't emit "unexpected token" errors if we are in recovering mode
    if (!parser->isRecovering)
    {
        if (parser->lastErrorLoc != parser->tokenReader.peekLoc())
        {
            parser->sink->diagnose(Diagnostics::UnexpectedTokenExpectedTokenType{
                .actualToken = TokenTypeToString(parser->tokenReader.peekTokenType()),
                .expectedToken = TokenTypeToString(expected),
                .location = parser->tokenReader.peekLoc()});
            parser->lastErrorLoc = parser->tokenReader.peekLoc();
        }
        // Switch into recovery mode, to suppress additional errors
        parser->isRecovering = true;
    }
}

static TokenType SkipToMatchingToken(TokenReader* reader, TokenType tokenType);

// Skip a singel balanced token, which is either a single token in
// the common case, or a matched pair of tokens for `()`, `[]`, and `{}`
static TokenType SkipBalancedToken(TokenReader* reader)
{
    TokenType tokenType = reader->advanceToken().getTypeTag();
    switch (tokenType)
    {
    default:
        break;

    case TokenType::LParent:
        tokenType = SkipToMatchingToken(reader, TokenType::RParent);
        break;
    case TokenType::LBrace:
        tokenType = SkipToMatchingToken(reader, TokenType::RBrace);
        break;
    case TokenType::LBracket:
        tokenType = SkipToMatchingToken(reader, TokenType::RBracket);
        break;
    }
    return tokenType;
}

// Skip balanced
static TokenType SkipToMatchingToken(TokenReader* reader, TokenType tokenType)
{
    for (;;)
    {
        if (reader->isAtEnd())
            return TokenType::EndOfFile;
        if (reader->peekTokenType() == tokenType)
        {
            reader->advanceToken();
            return tokenType;
        }
        SkipBalancedToken(reader);
    }
}

// Is the given token type one that is used to "close" a
// balanced construct.
static bool IsClosingToken(TokenType tokenType)
{
    switch (tokenType)
    {
    case TokenType::EndOfFile:
    case TokenType::RBracket:
    case TokenType::RParent:
    case TokenType::RBrace:
        return true;

    default:
        return false;
    }
}


// Expect an identifier token with the given content, and consume it.
Token Parser::ReadToken(const char* expected)
{
    if (tokenReader.peekTokenType() == TokenType::Identifier &&
        tokenReader.peekToken().getLogicalSpelling() == expected)
    {
        isRecovering = false;
        return tokenReader.advanceToken();
    }

    if (!isRecovering)
    {
        Unexpected(this, expected);
        return tokenReader.peekToken();
    }
    else
    {
        // Try to find a place to recover
        for (;;)
        {
            // The token we expected?
            // Then exit recovery mode and pretend like all is well.
            if (tokenReader.peekTokenType() == TokenType::Identifier &&
                tokenReader.peekToken().getLogicalSpelling() == expected)
            {
                isRecovering = false;
                return tokenReader.advanceToken();
            }


            // Don't skip past any "closing" tokens.
            if (IsClosingToken(tokenReader.peekTokenType()))
            {
                return tokenReader.peekToken();
            }

            // Skip balanced tokens and try again.
            SkipBalancedToken(&tokenReader);
        }
    }
}

Token Parser::ReadToken()
{
    return tokenReader.advanceToken();
}

static bool TryRecover(
    Parser* parser,
    TokenType const* recoverBefore,
    int recoverBeforeCount,
    TokenType const* recoverAfter,
    int recoverAfterCount)
{
    if (!parser->isRecovering)
        return true;

    // Determine if we are looking for common closing tokens,
    // so that we can know whether or we are allowed to skip
    // over them.

    bool lookingForEOF = false;
    bool lookingForRCurly = false;
    bool lookingForRParen = false;
    bool lookingForRSquare = false;

    for (int ii = 0; ii < recoverBeforeCount; ++ii)
    {
        switch (recoverBefore[ii])
        {
        default:
            break;

        case TokenType::EndOfFile:
            lookingForEOF = true;
            break;
        case TokenType::RBrace:
            lookingForRCurly = true;
            break;
        case TokenType::RParent:
            lookingForRParen = true;
            break;
        case TokenType::RBracket:
            lookingForRSquare = true;
            break;
        }
    }
    for (int ii = 0; ii < recoverAfterCount; ++ii)
    {
        switch (recoverAfter[ii])
        {
        default:
            break;

        case TokenType::EndOfFile:
            lookingForEOF = true;
            break;
        case TokenType::RBrace:
            lookingForRCurly = true;
            break;
        case TokenType::RParent:
            lookingForRParen = true;
            break;
        case TokenType::RBracket:
            lookingForRSquare = true;
            break;
        }
    }

    TokenReader* tokenReader = &parser->tokenReader;
    for (;;)
    {
        TokenType peek = tokenReader->peekTokenType();

        // Is the next token in our recover-before set?
        // If so, then we have recovered successfully!
        for (int ii = 0; ii < recoverBeforeCount; ++ii)
        {
            if (peek == recoverBefore[ii])
            {
                parser->isRecovering = false;
                return true;
            }
        }

        // If we are looking at a token in our recover-after set,
        // then consume it and recover
        for (int ii = 0; ii < recoverAfterCount; ++ii)
        {
            if (peek == recoverAfter[ii])
            {
                tokenReader->advanceToken();
                parser->isRecovering = false;
                return true;
            }
        }

        // Don't try to skip past end of file
        if (peek == TokenType::EndOfFile)
            return false;

        switch (peek)
        {
        // Don't skip past simple "closing" tokens, *unless*
        // we are looking for a closing token
        case TokenType::RParent:
        case TokenType::RBracket:
            if (lookingForRParen || lookingForRSquare || lookingForRCurly || lookingForEOF)
            {
                // We are looking for a closing token, so it is okay to skip these
            }
            else
                return false;
            break;

        // Don't skip a `}`, to avoid spurious errors,
        // with the exception of when we are looking for EOF
        case TokenType::RBrace:
            if (lookingForRCurly || lookingForEOF)
            {
                // We are looking for end-of-file, so it is okay to skip here
            }
            else
            {
                return false;
            }
        }

        // Skip balanced tokens and try again.
        TokenType skipped = SkipBalancedToken(tokenReader);

        // If we happened to find a matched pair of tokens, and
        // the end of it was a token we were looking for,
        // then recover here
        for (int ii = 0; ii < recoverAfterCount; ++ii)
        {
            if (skipped == recoverAfter[ii])
            {
                parser->isRecovering = false;
                return true;
            }
        }
    }
}

static bool TryRecoverBefore(Parser* parser, TokenType before0)
{
    TokenType recoverBefore[] = {before0};
    return TryRecover(parser, recoverBefore, 1, nullptr, 0);
}

// Default recovery strategy, to use inside `{}`-delimeted blocks.
static bool TryRecover(Parser* parser)
{
    TokenType recoverBefore[] = {TokenType::RBrace};
    TokenType recoverAfter[] = {TokenType::Semicolon};
    return TryRecover(parser, recoverBefore, 1, recoverAfter, 1);
}

Token Parser::readTokenImpl(TokenType expected, bool forceSkippingToClosingToken)
{
    if (tokenReader.peekTokenType() == expected)
    {
        isRecovering = false;
        sameTokenPeekedTimes = 0;
        return tokenReader.advanceToken();
    }

    if (!isRecovering)
    {
        Unexpected(this, expected);
        if (!forceSkippingToClosingToken)
            return tokenReader.peekToken();
        switch (expected)
        {
        case TokenType::RBrace:
        case TokenType::RParent:
        case TokenType::RBracket:
            break;
        default:
            return tokenReader.peekToken();
        }
    }

    // Try to find a place to recover
    if (TryRecoverBefore(this, expected))
    {
        isRecovering = false;
        return tokenReader.advanceToken();
    }
    // This could be dangerous: if `ReadToken()` is being called
    // in a loop we may never make forward progress, so we use
    // a counter to limit the maximum amount of times we are allowed
    // to peek the same token. If the outter parsing logic is
    // correct, we will pop back to the right level. If there are
    // erroneous parsing logic, this counter is to prevent us
    // looping infinitely.
    static const int kMaxTokenPeekCount = 64;
    sameTokenPeekedTimes++;
    if (sameTokenPeekedTimes < kMaxTokenPeekCount)
        return tokenReader.peekToken();
    else
    {
        sameTokenPeekedTimes = 0;
        return tokenReader.advanceToken();
    }
}

Token Parser::ReadToken(TokenType expected)
{
    return readTokenImpl(expected, false);
}

Token Parser::ReadMatchingToken(TokenType expected)
{
    return readTokenImpl(expected, true);
}

bool Parser::LookAheadToken(const char* string, int offset)
{
    TokenReader r = tokenReader;
    for (int ii = 0; ii < offset; ++ii)
        r.advanceToken();

    return r.peekTokenType() == TokenType::Identifier &&
           r.peekToken().getLogicalSpelling() == string;
}

bool Parser::LookAheadToken(TokenType type, int offset)
{
    TokenReader r = tokenReader;
    for (int ii = 0; ii < offset; ++ii)
        r.advanceToken();

    return r.peekTokenType() == type;
}

bool Parser::LookAheadToken(TokenType type)
{
    return tokenReader.peekTokenType() == type;
}

bool Parser::LookAheadToken(const char* string)
{
    const auto& token = tokenReader.peekToken();
    return token.getTypeTag() == TokenType::Identifier && token.getLogicalSpelling() == string;
}

// Consume a token and return true it if matches, otherwise false
bool AdvanceIf(Parser* parser, TokenType tokenType)
{
    if (parser->LookAheadToken(tokenType))
    {
        parser->ReadToken();
        return true;
    }
    return false;
}

bool AdvanceIf(Parser* parser, TokenType tokenType, Token* outToken)
{
    if (parser->LookAheadToken(tokenType))
    {
        *outToken = parser->ReadToken();
        return true;
    }
    return false;
}

// Consume a token and return true it if matches, otherwise false
bool AdvanceIf(Parser* parser, char const* text)
{
    if (parser->LookAheadToken(text))
    {
        parser->ReadToken();
        return true;
    }
    return false;
}

bool AdvanceIf(Parser* parser, char const* text, Token* outToken)
{
    if (parser->LookAheadToken(text))
    {
        *outToken = parser->ReadToken();
        return true;
    }
    return false;
}

/// Information on how to parse certain pairs of matches tokens
struct MatchedTokenInfo
{
    /// The token type that opens the pair
    TokenType openTokenType;

    /// The token type that closes the pair
    TokenType closeTokenType;

    /// A list of token types that should lead the parser
    /// to abandon its search for a matchign closing token
    /// (terminated by `TokenType::EndOfFile`).
    TokenType const* bailAtCloseTokens;
};
static const TokenType kMatchedToken_BailAtEOF[] = {TokenType::EndOfFile};
static const TokenType kMatchedToken_BailAtCurlyBraceOrEOF[] = {
    TokenType::RBrace,
    TokenType::EndOfFile};
static const MatchedTokenInfo kMatchedTokenInfos[] = {
    {TokenType::LParent, TokenType::RParent, kMatchedToken_BailAtCurlyBraceOrEOF},
    {TokenType::LBracket, TokenType::RBracket, kMatchedToken_BailAtCurlyBraceOrEOF},
    {TokenType::LBrace, TokenType::RBrace, kMatchedToken_BailAtEOF},
    {TokenType::Unknown, TokenType::EndOfFile, kMatchedToken_BailAtEOF},
};

/// Expect to enter a matched region starting with `tokenType`
///
/// Returns `true` on a match and `false` if a region is not entered.
bool beginMatch(Parser* parser, MatchedTokenType type)
{
    auto& info = kMatchedTokenInfos[int(type)];
    bool result = peekTokenType(parser) == info.openTokenType;
    parser->ReadToken(info.openTokenType);
    return result;
}

// Consume a token and return true if it matches, otherwise check
// for end-of-file and expect that token (potentially producing
// an error) and return true to maintain forward progress.
// Otherwise return false.
bool AdvanceIfMatch(Parser* parser, MatchedTokenType type, Token* outToken)
{
    // The behavior of the seatch for a match can depend on the
    // type of matches tokens we are parsing.
    //
    auto& info = kMatchedTokenInfos[int(type)];

    // First, if the parser is already in a state where it is recovering
    // from an earlier syntax error, we want to give it a fighting chance
    // to recover here, because we know a token type we are looking for.
    //
    // Basically, if the parser can skip ahead some number of tokens to
    // find a token of the correct type to close this matched list, then
    // we would like to do so.
    //
    // Note: this behavior does not mean that any syntax error in a list
    // will automatically skip the remainder of the list. The reason is
    // that most syntax lists have a separate or terminator (e.g., a
    // comma or semicolon), and reading in a separator will also serve
    // to recover the parser. The case here is only going to come up
    // when the lookahead for a separator/terminator already failed.
    //
    if (parser->isRecovering)
    {
        TryRecoverBefore(parser, info.closeTokenType);
    }

    // If the result of our recovery effort is that we are looking
    // at the token type we wanted, we can consume it and return,
    // with the parser happily recovered.
    //
    if (AdvanceIf(parser, info.closeTokenType, outToken))
        return true;

    // Otherwise, we know that we haven't yet recovered.
    // The challenge here is that `AdvanceIfMatch()` is almost always
    // called in a loop, and we need that loop to terminate at
    // some point.
    //
    // Each of the types of matched tokens is assocaited with a
    // list of token types where we should "bail" from our search
    // for a closing token and exit a nested construct.
    // In the simplest terms, when looking for `)` or `]` we will
    // bail on a `}` or end-of-file, while when looking for a `}`
    // we will only bail on an end-of-file.
    //
    auto nextTokenType = parser->tokenReader.peekTokenType();
    for (auto bailAtTokenTypePtr = info.bailAtCloseTokens;; bailAtTokenTypePtr++)
    {
        auto bailAtTokenType = *bailAtTokenTypePtr;
        if (nextTokenType == bailAtTokenType)
        {
            // If we are going to bail out of the loop here, then
            // we make sure to try to read the token type we were
            // originally looking for, even though we know it will
            // fail.
            //
            // If we are already in recovery mode, this will do nothing.
            // If we *aren't* in recovery mode, this step is what leads
            // the parser to output an error message like "expected
            // a `)`, found a `}`" which is pretty much exactly what
            // we want.
            //
            *outToken = parser->ReadToken(info.closeTokenType);
            return true;
        }

        // The list of token types that should cause us to "bail" on
        // our search is always terminated by the EOF token type, so
        // we don't want to read past that one.
        //
        if (bailAtTokenType == TokenType::EndOfFile)
            break;
    }
    return false;
}

bool AdvanceIfMatch(Parser* parser, MatchedTokenType type)
{
    Token ignored;
    return AdvanceIfMatch(parser, type, &ignored);
}

// Add a modifier to a list of modifiers being built
static void AddModifier(Modifier*** ioModifierLink, Modifier* modifier)
{
    Modifier**& modifierLink = *ioModifierLink;

    // We'd like to add the modifier to the end of the list,
    // but we need to be careful, in case there is a "shared"
    // section of modifiers for multiple declarations.
    //
    // TODO: This whole approach is a mess because we are "accidentally quadratic"
    // when adding many modifiers.
    for (;;)
    {
        // At end of the chain? Done.
        if (!*modifierLink)
            break;

        // About to look at shared modifiers? Done.
        Modifier* linkMod = *modifierLink;
        if (as<SharedModifiers>(linkMod))
        {
            break;
        }

        // Otherwise: keep traversing the modifier list.
        modifierLink = &(*modifierLink)->next;
    }

    // Splice the modifier into the linked list

    // We need to deal with the case where the modifier to
    // be spliced in might actually be a modifier *list*,
    // so that we actually want to splice in at the
    // end of the new list...
    auto spliceLink = &modifier->next;
    while (*spliceLink)
        spliceLink = &(*spliceLink)->next;

    // Do the splice.
    *spliceLink = *modifierLink;

    *modifierLink = modifier;
    modifierLink = &modifier->next;
}

void addModifier(ModifiableSyntaxNode* syntax, Modifier* modifier)
{
    auto modifierLink = &syntax->modifiers.first;
    AddModifier(&modifierLink, modifier);
}

//
// '::'? identifier ('::' identifier)*
static Token parseAttributeName(Parser* parser, Token& outOriginalLastToken)
{
    const SourceLoc scopedIdSourceLoc = parser->tokenReader.peekLoc();

    // Strip initial :: if there is one
    const TokenType initialTokenType = parser->tokenReader.peekTokenType();
    if (initialTokenType == TokenType::Scope)
    {
        parser->ReadToken(TokenType::Scope);
    }
    if (parser->LookAheadToken(TokenType::CompletionRequest))
        return parser->ReadToken();

    const Token firstIdentifier = parser->ReadToken(TokenType::Identifier);
    outOriginalLastToken = firstIdentifier;
    if (initialTokenType != TokenType::Scope &&
        parser->tokenReader.peekTokenType() != TokenType::Scope)
    {
        return firstIdentifier;
    }

    // Build up scoped string
    StringBuilder scopedIdentifierBuilder;
    if (initialTokenType == TokenType::Scope)
    {
        scopedIdentifierBuilder.append('_');
    }
    scopedIdentifierBuilder.append(firstIdentifier.getLogicalSpelling());

    while (parser->tokenReader.peekTokenType() == TokenType::Scope)
    {
        parser->ReadToken(TokenType::Scope);
        scopedIdentifierBuilder.append('_');

        const Token nextIdentifier(parser->ReadToken(TokenType::Identifier));
        outOriginalLastToken = nextIdentifier;
        scopedIdentifierBuilder.append(nextIdentifier.getLogicalSpelling());
    }

    auto name = parser->getNamePool()->getName(scopedIdentifierBuilder.getUnownedSlice());
    return parser->astBuilder->getTokenPool()->createToken(
        TokenType::Identifier,
        name,
        scopedIdSourceLoc);
}

// Parse HLSL-style `[name(arg, ...)]` style "attribute" modifiers
static void ParseSquareBracketAttributes(Parser* parser, Modifier*** ioModifierLink)
{
    parser->ReadToken(TokenType::LBracket);

    const bool hasDoubleBracket = AdvanceIf(parser, TokenType::LBracket);

    for (;;)
    {
        // Note: When parsing we just construct an AST node for an
        // "unchecked" attribute, and defer all detailed semantic
        // checking until later.
        //
        // An alternative would be to perform lookup of an `AttributeDecl`
        // at this point, similar to what we do for `SyntaxDecl`, but it
        // seems better to not complicate the parsing process any more.
        //

        Token originalLastToken;
        Token nameToken = parseAttributeName(parser, originalLastToken);

        UncheckedAttribute* modifier = parser->astBuilder->create<UncheckedAttribute>();
        modifier->keywordName = nameToken.getName();
        modifier->loc = originalLastToken.getLoc();
        modifier->scope = parser->currentScope;
        modifier->originalIdentifierToken = originalLastToken;

        if (AdvanceIf(parser, TokenType::LParent))
        {
            // HLSL-style `[name(arg0, ...)]` attribute

            while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
            {
                auto arg = parser->ParseArgExpr();
                if (arg)
                {
                    modifier->args.add(arg);
                }

                if (AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
                    break;


                parser->ReadToken(TokenType::Comma);
            }
        }
        AddModifier(ioModifierLink, modifier);


        if (AdvanceIfMatch(parser, MatchedTokenType::SquareBrackets))
            break;

        // If there is a comma consume it. It appears that the comma is optional.
        AdvanceIf(parser, TokenType::Comma);
    }

    if (hasDoubleBracket)
    {
        // Read the second ]
        parser->ReadToken(TokenType::RBracket);
    }
}

static Modifier* parseUncheckedGLSLLayoutAttribute(Parser* parser, NameLoc& nameLoc)
{
    // Only valued GLSL layout qualifiers should be parsed here.
    if (!AdvanceIf(parser, TokenType::OpAssign))
    {
        return parser->astBuilder->create<GLSLUnparsedLayoutModifier>();
    }

    UncheckedGLSLLayoutAttribute* attr;

#define CASE(key, ResultType)                            \
    if (nameLoc.name->text == #key)                      \
    {                                                    \
        attr = parser->astBuilder->create<ResultType>(); \
    }                                                    \
    else

    CASE(binding, UncheckedGLSLBindingLayoutAttribute)
    CASE(set, UncheckedGLSLSetLayoutAttribute)
    CASE(offset, UncheckedGLSLOffsetLayoutAttribute)
    CASE(input_attachment_index, UncheckedGLSLInputAttachmentIndexLayoutAttribute)
    CASE(location, UncheckedGLSLLocationLayoutAttribute)
    CASE(index, UncheckedGLSLIndexLayoutAttribute)
    CASE(constant_id, UncheckedGLSLConstantIdAttribute)
    {
        attr = parser->astBuilder->create<UncheckedGLSLLayoutAttribute>();
    }
#undef CASE

    attr->keywordName = nameLoc.name;
    attr->loc = nameLoc.loc;

    Expr* arg = parser->ParseArgExpr();
    if (arg)
    {
        attr->args.add(arg);
    }

    return attr;
}

static TokenType peekTokenType(Parser* parser)
{
    return parser->tokenReader.peekTokenType();
}

/// Peek the token `offset` tokens after the cursor
static TokenType peekTokenType(Parser* parser, int offset)
{
    TokenReader r = parser->tokenReader;
    for (int ii = 0; ii < offset; ++ii)
        r.advanceToken();
    return r.peekTokenType();
}

static Token advanceToken(Parser* parser)
{
    return parser->ReadToken();
}

static Token peekToken(Parser* parser)
{
    return parser->tokenReader.peekToken();
}

static SyntaxDecl* tryLookUpSyntaxDecl(
    Parser* parser,
    Name* name,
    LookupMask syntaxLookupMask = LookupMask::Default)
{
    // Let's look up the name and see what we find.

    auto lookupResult = lookUp(
        parser->astBuilder,
        nullptr, // no semantics visitor available yet
        name,
        parser->currentScope,
        syntaxLookupMask,
        true);

    // If we didn't find anything, or the result was overloaded,
    // then we aren't going to be able to extract a single decl.
    if (!lookupResult.isValid() || lookupResult.isOverloaded())
        return nullptr;

    auto decl = lookupResult.item.declRef.getDecl();
    if (auto syntaxDecl = as<SyntaxDecl>(decl))
    {
        return syntaxDecl;
    }
    else
    {
        return nullptr;
    }
}

template<typename T>
bool tryParseUsingSyntaxDeclImpl(Parser* parser, SyntaxDecl* syntaxDecl, T** outSyntax)
{
    if (!syntaxDecl)
        return false;

    if (!syntaxDecl->syntaxClass.isSubClassOf<T>())
        return false;

    // Consume the token that specified the keyword
    auto keywordToken = advanceToken(parser);

    NodeBase* parsedObject = syntaxDecl->parseCallback(parser, syntaxDecl->parseUserData);
    if (!parsedObject)
    {
        return false;
    }

    auto innerParsedObject = parsedObject;
    auto genericDecl = as<GenericDecl>(parsedObject);
    if (genericDecl)
        innerParsedObject = genericDecl->inner;

    auto syntax = as<T>(innerParsedObject);
    if (syntax)
    {
        if (!syntax->loc.isValid())
        {
            syntax->loc = keywordToken.getLoc();
            if (genericDecl)
            {
                genericDecl->nameAndLoc.loc = syntax->loc;
                genericDecl->loc = syntax->loc;
            }
            if (auto decl = as<Decl>(syntax))
                decl->nameAndLoc.loc = syntax->loc;
        }
    }
    else if (parsedObject)
    {
        // Something was parsed, but it didn't have the expected type!
        SLANG_DIAGNOSE_UNEXPECTED(
            parser->sink,
            keywordToken,
            "parser callback did not return the expected type");
    }

    if (auto converted = as<T>(parsedObject))
    {
        *outSyntax = converted;
        return true;
    }
    return false;
}

template<typename T>
bool tryParseUsingSyntaxDecl(
    Parser* parser,
    T** outSyntax,
    LookupMask syntaxLookupMask = LookupMask::Default)
{
    if (peekTokenType(parser) != TokenType::Identifier)
        return false;

    auto nameToken = peekToken(parser);
    auto name = nameToken.getName();

    auto syntaxDecl = tryLookUpSyntaxDecl(parser, name, syntaxLookupMask);

    if (!syntaxDecl)
        return false;

    return tryParseUsingSyntaxDeclImpl<T>(parser, syntaxDecl, outSyntax);
}

static void maybeUpgradeLanguageVersionFromLegacy(SlangLanguageVersion& ver)
{
    if (ver == SLANG_LANGUAGE_VERSION_LEGACY)
    {
        ver = SLANG_LANGUAGE_VERSION_2025;
    }
}

static Modifiers ParseModifiers(Parser* parser, LookupMask modifierLookupMask = LookupMask::Default)
{
    Modifiers modifiers;
    Modifier** modifierLink = &modifiers.first;
    for (;;)
    {
        switch (peekTokenType(parser))
        {
        default:
            // If we don't see a token type that we recognize, then
            // assume we are done with the modifier sequence.
            return modifiers;

        case TokenType::Identifier:
            {
                // We see an identifier ahead, and it might be the name
                // of a modifier keyword of some kind.

                Token nameToken = peekToken(parser);

                Modifier* parsedModifier = nullptr;
                if (tryParseUsingSyntaxDecl<Modifier>(parser, &parsedModifier, modifierLookupMask))
                {
                    parsedModifier->keywordName = nameToken.getName();
                    if (!parsedModifier->loc.isValid())
                    {
                        parsedModifier->loc = nameToken.getLoc();
                    }
                    if (as<VisibilityModifier>(parsedModifier))
                    {
                        if (auto currentModule = parser->getCurrentModuleDecl())
                            maybeUpgradeLanguageVersionFromLegacy(currentModule->languageVersion);
                    }
                    AddModifier(&modifierLink, parsedModifier);
                    continue;
                }
                else if (AdvanceIf(parser, "no_diff"))
                {
                    parsedModifier = parser->astBuilder->create<NoDiffModifier>();
                    parsedModifier->keywordName = nameToken.getName();
                    parsedModifier->loc = nameToken.getLoc();
                    AddModifier(&modifierLink, parsedModifier);
                    continue;
                }
                else if (parser->getSourceLanguage() == SourceLanguage::GLSL)
                {
                    if (AdvanceIf(parser, "flat"))
                    {
                        parsedModifier = parser->astBuilder->create<HLSLNoInterpolationModifier>();
                        parsedModifier->keywordName = nameToken.getName();
                        parsedModifier->loc = nameToken.getLoc();
                        AddModifier(&modifierLink, parsedModifier);
                        continue;
                    }
                }
                // If there was no match for a modifier keyword, then we
                // must be at the end of the modifier sequence
                return modifiers;
            }
            break;

        // HLSL uses `[attributeName]` style for its modifiers, which closely
        // matches the C++ `[[attributeName]]` style.
        case TokenType::LBracket:
            ParseSquareBracketAttributes(parser, &modifierLink);
            break;
        }
    }
}

static Name* getName(Parser* parser, String const& text)
{
    return parser->getNamePool()->getName(text);
}

static bool expect(Parser* parser, TokenType tokenType)
{
    return parser->ReadToken(tokenType).getTypeTag() == tokenType;
}

static NameLoc expectIdentifier(Parser* parser)
{
    if (!parser->hasSeenCompletionToken && parser->LookAheadToken(TokenType::CompletionRequest))
        parser->hasSeenCompletionToken = true;
    return NameLoc(parser->ReadToken(TokenType::Identifier));
}

static void parseFileReferenceDeclBase(Parser* parser, FileReferenceDeclBase* decl)
{
    decl->scope = parser->currentScope;
    decl->startLoc = parser->tokenReader.peekLoc();

    if (peekTokenType(parser) == TokenType::StringLiteral)
    {
        auto nameToken = parser->ReadToken(TokenType::StringLiteral);
        auto nameString = getFileNameTokenValue(nameToken);
        auto moduleName = getName(parser, nameString);

        decl->moduleNameAndLoc = NameLoc(moduleName, nameToken.getLoc());
    }
    else
    {
        auto moduleNameAndLoc = expectIdentifier(parser);

        // We allow a dotted format for the name, as sugar
        if (peekTokenType(parser) == TokenType::Dot)
        {
            StringBuilder sb;
            sb << getText(moduleNameAndLoc.name);
            while (AdvanceIf(parser, TokenType::Dot))
            {
                sb << "/";
                sb << parser->ReadToken(TokenType::Identifier).getLogicalSpelling();
            }

            moduleNameAndLoc.name = getName(parser, sb.produceString());
        }

        decl->moduleNameAndLoc = moduleNameAndLoc;
    }
    decl->endLoc = parser->tokenReader.peekLoc();
    parser->ReadToken(TokenType::Semicolon);
}

static NodeBase* parseImportDecl(Parser* parser, void* /*userData*/)
{
    auto decl = parser->astBuilder->create<ImportDecl>();
    parseFileReferenceDeclBase(parser, decl);

    if (decl->moduleNameAndLoc.name && getText(decl->moduleNameAndLoc.name) == "glsl")
    {
        // Actual GLSL receives a synthetic import in `parseSourceFile`, so spelling it in the
        // source is redundant. Importing GLSL declarations and operator rules into HLSL is
        // suspicious but remains a warning for compatibility. Legacy Slang source may still use
        // the import, but Slang 202c removes that compatibility path.
        if (parser->getSourceLanguage() == SourceLanguage::GLSL)
        {
            parser->sink->diagnose(
                Diagnostics::RedundantGlslModuleImport{.location = decl->moduleNameAndLoc.loc});
        }
        else if (parser->getSourceLanguage() == SourceLanguage::HLSL)
        {
            parser->sink->diagnose(
                Diagnostics::GlslModuleImportInHlsl{.location = decl->moduleNameAndLoc.loc});
        }
        else if (
            parser->getSourceLanguage() == SourceLanguage::Slang &&
            parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_202C)
        {
            // `parseTranslationUnit` installs the preprocessed module-wide language version before
            // parsing any primary file, so this also applies when a later file selects 202c.
            parser->sink->diagnose(Diagnostics::GlslModuleImportNotAllowedInSlang202c{
                .location = decl->moduleNameAndLoc.loc});
        }
    }
    return decl;
}

static NodeBase* parseIncludeDecl(Parser* parser, void* /*userData*/)
{
    auto decl = parser->astBuilder->create<IncludeDecl>();
    parseFileReferenceDeclBase(parser, decl);
    if (auto currentModule = parser->getCurrentModuleDecl())
        maybeUpgradeLanguageVersionFromLegacy(currentModule->languageVersion);
    return decl;
}

static NodeBase* parseImplementingDecl(Parser* parser, void* /*userData*/)
{
    auto decl = parser->astBuilder->create<ImplementingDecl>();
    parseFileReferenceDeclBase(parser, decl);
    return decl;
}

static NodeBase* parseModuleDeclarationDecl(Parser* parser, void* /*userData*/)
{
    auto decl = parser->astBuilder->create<ModuleDeclarationDecl>();
    auto moduleDecl = parser->getCurrentModuleDecl();
    if (parser->LookAheadToken(TokenType::Identifier))
    {
        auto nameToken = parser->ReadToken(TokenType::Identifier);
        decl->nameAndLoc.name = parser->getNamePool()->getName(nameToken.getLogicalSpelling());
        decl->nameAndLoc.loc = nameToken.getLoc();
        if (moduleDecl)
            moduleDecl->nameAndLoc = decl->nameAndLoc;
    }
    else if (parser->LookAheadToken(TokenType::StringLiteral))
    {
        auto nameToken = parser->ReadToken(TokenType::StringLiteral);
        decl->nameAndLoc.name = parser->getNamePool()->getName(getFileNameTokenValue(nameToken));
        decl->nameAndLoc.loc = nameToken.getLoc();
        if (moduleDecl)
            moduleDecl->nameAndLoc = decl->nameAndLoc;
    }
    else
    {
        if (moduleDecl)
            decl->nameAndLoc.name = moduleDecl->getName();
        decl->nameAndLoc.loc = parser->tokenReader.peekLoc();
    }
    parser->ReadToken(TokenType::Semicolon);
    if (auto currentModule = parser->getCurrentModuleDecl())
        maybeUpgradeLanguageVersionFromLegacy(currentModule->languageVersion);
    return decl;
}

// Parse a declaration name, which may be an ordinary identifier or an
// `operator <op>` name. When `outIsValidOperatorName` is non-null, it is set to
// true only if an `operator` keyword was followed by a *valid* operator token
// (so a malformed `operator <garbage>`, which already reports `InvalidOperator`,
// is not additionally flagged downstream).
static NameLoc ParseDeclName(Parser* parser, bool* outIsValidOperatorName = nullptr)
{
    if (outIsValidOperatorName)
        *outIsValidOperatorName = false;

    if (AdvanceIf(parser, "operator"))
    {
        auto nameToken = parser->ReadToken();
        auto operatorSpelling = nameToken.getLogicalSpelling();
        bool isValidOperator = true;
        switch (nameToken.getTypeTag())
        {
        case TokenType::OpAdd:
        case TokenType::OpSub:
        case TokenType::OpMul:
        case TokenType::OpDiv:
        case TokenType::OpMod:
        case TokenType::OpNot:
        case TokenType::OpBitNot:
        case TokenType::OpLsh:
        case TokenType::OpRsh:
        case TokenType::OpEql:
        case TokenType::OpNeq:
        case TokenType::OpGreater:
        case TokenType::OpLess:
        case TokenType::OpGeq:
        case TokenType::OpLeq:
        case TokenType::OpAnd:
        case TokenType::OpOr:
        case TokenType::OpBitXor:
        case TokenType::OpBitAnd:
        case TokenType::OpBitOr:
        case TokenType::OpInc:
        case TokenType::OpDec:
        case TokenType::OpAddAssign:
        case TokenType::OpSubAssign:
        case TokenType::OpMulAssign:
        case TokenType::OpDivAssign:
        case TokenType::OpModAssign:
        case TokenType::OpShlAssign:
        case TokenType::OpShrAssign:
        case TokenType::OpOrAssign:
        case TokenType::OpAndAssign:
        case TokenType::OpXorAssign:

        // Note(tfoley): A bit of a hack:
        case TokenType::Comma:
        case TokenType::OpAssign:
            break;
        case TokenType::LParent:
            parser->ReadToken(TokenType::RParent);
            operatorSpelling = toSlice("()");
            break;

        case TokenType::QuestionMark:
            if (AdvanceIf(parser, TokenType::Colon))
            {
                operatorSpelling = toSlice("?:");
                break;
            }
            [[fallthrough]];
        default:
            parser->sink->diagnose(Diagnostics::InvalidOperator{
                .op = nameToken.getLogicalSpelling(),
                .location = nameToken.getLoc()});
            isValidOperator = false;
            break;
        }

        if (outIsValidOperatorName)
            *outIsValidOperatorName = isValidOperator;

        return NameLoc(getName(parser, operatorSpelling), nameToken.getLoc());
    }
    else
    {
        return expectIdentifier(parser);
    }
}

// Parse a static member name after `::`. When `__subscript` is itself followed by `::`, as in
// `Type::__subscript::get`, translate the declaration keyword to the `SubscriptDecl`'s internal
// `operator[]` name. The trailing scope token is required: without it, preserve the literal
// identifier so expressions such as `Type::__subscript()` keep their ordinary meaning.
static NameLoc ParseStaticMemberName(Parser* parser)
{
    if (parser->LookAheadToken("__subscript") && parser->LookAheadToken(TokenType::Scope, 1))
    {
        auto subscriptToken = parser->ReadToken("__subscript");
        return NameLoc(getSubscriptOperatorName(parser->astBuilder), subscriptToken.getLoc());
    }
    return expectIdentifier(parser);
}

// A "declarator" as used in C-style languages
struct Declarator : RefObject
{
    // Different cases of declarator appear as "flavors" here
    enum class Flavor
    {
        name,
        Pointer,
        Array,
    };
    Flavor flavor;
};

// The most common case of declarator uses a simple name
struct NameDeclarator : Declarator
{
    NameLoc nameAndLoc;

    // True if the name came from `operator <op>` syntax. Such a name is only
    // valid for a function declaration; `UnwrapDeclarator` diagnoses it for any
    // other declaration kind unless the caller opts in via `allowOperatorName`.
    bool isOperatorName = false;
};

// A declarator that declares a pointer type
struct PointerDeclarator : Declarator
{
    // location of the `*` token
    SourceLoc starLoc;

    RefPtr<Declarator> inner;
};

// A declarator that declares an array type
struct ArrayDeclarator : Declarator
{
    RefPtr<Declarator> inner;

    // location of the `[` token
    SourceLoc openBracketLoc;

    // The expression that yields the element count, or NULL
    Expr* elementCountExpr = nullptr;
};

// "Unwrapped" information about a declarator
struct DeclaratorInfo
{
    Expr* typeSpec = nullptr;
    NameLoc nameAndLoc;
    Modifiers semantics;
    Expr* initializer = nullptr;
};

// Add a member declaration to its container, and ensure that its
// parent link is set up correctly.
static void AddMember(ContainerDecl* container, Decl* member)
{
    if (container)
    {
        container->addMember(member);
    }
}

static void AddMember(Scope* scope, Decl* member)
{
    if (scope)
    {
        scope->containerDecl->addMember(member);
    }
}

// Warn if `nameAndLoc` names a type keyword that can't be used as an ordinary
// name (defined below; forward-declared here for the generic-parameter site).
static void maybeDiagnoseKeywordUsedAsName(Parser* parser, const NameLoc& nameAndLoc);

static Decl* ParseGenericParamDecl(Parser* parser, GenericDecl* genericDecl)
{
    // simple syntax to introduce a value parameter
    if (AdvanceIf(parser, "let"))
    {
        if (AdvanceIf(parser, "each"))
        {
            auto paramDecl = parser->astBuilder->create<GenericValuePackParamDecl>();
            parser->FillPosition(paramDecl);
            paramDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
            if (AdvanceIf(parser, TokenType::Colon))
            {
                paramDecl->type = parser->ParseTypeExp();
            }
            return paramDecl;
        }
        auto paramDecl = parser->astBuilder->create<GenericValueParamDecl>();
        parser->FillPosition(paramDecl);
        paramDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
        if (AdvanceIf(parser, TokenType::Colon))
        {
            paramDecl->type = parser->ParseTypeExp();
        }
        if (AdvanceIf(parser, TokenType::OpAssign))
        {
            paramDecl->initExpr = parser->ParseInitExpr();
        }
        return paramDecl;
    }
    Decl* paramDecl = nullptr;
    if (AdvanceIf(parser, "each"))
    {
        // Disambiguate between a type pack parameter (`each T`)
        // and a value pack parameter in traditional syntax (`each int D`).
        // If the next token is an identifier followed by a comma, '>', or ':',
        // it's a type pack. Otherwise it's a value pack with type-first syntax.
        bool isTypePack = parser->LookAheadToken(TokenType::Identifier);
        if (isTypePack)
        {
            auto nextNextTokenType = peekTokenType(parser, 1);
            switch (nextNextTokenType)
            {
            case TokenType::Colon:
            case TokenType::Comma:
            case TokenType::OpGreater:
                break;
            default:
                isTypePack = false;
                break;
            }
        }
        if (isTypePack)
        {
            paramDecl = parser->astBuilder->create<GenericTypePackParamDecl>();
            parser->FillPosition(paramDecl);
            paramDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
        }
        else
        {
            auto valuePackParamDecl = parser->astBuilder->create<GenericValuePackParamDecl>();
            parser->FillPosition(valuePackParamDecl);
            valuePackParamDecl->type = parser->ParseTypeExp();
            valuePackParamDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
            return valuePackParamDecl;
        }
    }
    else
    {
        if (AdvanceIf(parser, "functype"))
        {
            // Parse a functype generic param.
            paramDecl = parser->astBuilder->create<GenericTypeParamDecl>();
            paramDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));

            // Create a func-type-constraint and add it.
            auto paramConstraint = parser->astBuilder->create<GenericTypeConstraintDecl>();
            parser->FillPosition(paramConstraint);
        }
        else
        {
            // Disambiguate between a type parameter and a value parameter.
            // If next token is "typename", then it is a type parameter.
            bool isTypeParam = AdvanceIf(parser, "typename");
            if (!isTypeParam)
            {
                // Otherwise, if the next token is an identifier, followed by a colon, comma, '=' or
                // '>', then it is a type parameter.
                isTypeParam = parser->LookAheadToken(TokenType::Identifier);
                auto nextNextTokenType = peekTokenType(parser, 1);
                switch (nextNextTokenType)
                {
                case TokenType::Colon:
                case TokenType::Comma:
                case TokenType::OpGreater:
                case TokenType::OpAssign:
                    break;
                default:
                    isTypeParam = false;
                    break;
                }
            }

            if (isTypeParam)
            {
                // Parse as a type parameter.
                paramDecl = parser->astBuilder->create<GenericTypeParamDecl>();
                parser->FillPosition(paramDecl);
                paramDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
            }
            else
            {
                // Parse as a traditional syntax value parameter in the form of `type paramName`.
                auto valueParamDecl = parser->astBuilder->create<GenericValueParamDecl>();
                parser->FillPosition(valueParamDecl);
                valueParamDecl->type = parser->ParseTypeExp();
                valueParamDecl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
                if (AdvanceIf(parser, TokenType::OpAssign))
                {
                    valueParamDecl->initExpr = parser->ParseInitExpr();
                }
                return valueParamDecl;
            }
        }
    }
    if (AdvanceIf(parser, TokenType::Colon))
    {
        // The user is apply a constraint to this type parameter...
        auto paramType = DeclRefType::create(parser->astBuilder, DeclRef<Decl>(paramDecl));

        auto paramConstraint = parser->astBuilder->create<GenericTypeConstraintDecl>();
        parser->FillPosition(paramConstraint);

        auto paramTypeExpr = parser->astBuilder->create<SharedTypeExpr>();
        paramTypeExpr->loc = paramDecl->loc;
        paramTypeExpr->base.type = paramType;
        paramTypeExpr->type = QualType(parser->astBuilder->getTypeType(paramType));

        paramConstraint->sub = TypeExp(paramTypeExpr);
        paramConstraint->sup = parser->ParseTypeExp();

        AddMember(genericDecl, paramConstraint);
    }
    if (auto typeParameter = as<GenericTypeParamDecl>(paramDecl))
    {
        if (AdvanceIf(parser, TokenType::OpAssign))
        {
            typeParameter->initType = parser->ParseTypeExp();
        }
    }
    return paramDecl;
}

template<typename TFunc>
static void ParseGenericDeclImpl(Parser* parser, GenericDecl* decl, const TFunc& parseInnerFunc)
{
    parser->ReadToken(TokenType::OpLess);
    parser->genericDepth++;
    for (;;)
    {
        const TokenType tokenType = parser->tokenReader.peekTokenType();
        if (tokenType == TokenType::OpGreater || tokenType == TokenType::EndOfFile)
        {
            break;
        }

        auto currentCursor = parser->tokenReader.getCursor();

        auto genericParam = ParseGenericParamDecl(parser, decl);
        // A generic parameter named with a type keyword (e.g. `<int struct>` or
        // `<struct>`) is just as unreferenceable as any other such name, and the
        // several `ParseGenericParamDecl` exits read the name directly without
        // reaching the other hook sites, so warn here at the single shared point.
        if (genericParam)
            maybeDiagnoseKeywordUsedAsName(parser, genericParam->nameAndLoc);
        AddMember(decl, genericParam);

        // Make sure we make forward progress.
        if (parser->tokenReader.getCursor() == currentCursor)
            advanceToken(parser);

        if (parser->LookAheadToken(TokenType::OpGreater))
            break;

        if (!AdvanceIf(parser, TokenType::Comma))
            break;
    }
    parser->genericDepth--;
    parser->ReadToken(TokenType::OpGreater);
    decl->inner = parseInnerFunc(decl);
    decl->inner->parentDecl = decl;

    // A generic decl hijacks the name of the declaration
    // it wraps, so that lookup can find it.
    if (decl->inner)
    {
        decl->nameAndLoc = decl->inner->nameAndLoc;
        decl->loc = decl->inner->loc;
    }
}

template<typename ParseFunc>
static Decl* parseOptGenericDecl(Parser* parser, const ParseFunc& parseInner)
{
    // TODO: may want more advanced disambiguation than this...
    if (parser->LookAheadToken(TokenType::OpLess))
    {
        GenericDecl* genericDecl = parser->astBuilder->create<GenericDecl>();
        parser->FillPosition(genericDecl);
        parser->PushScope(genericDecl);
        ParseGenericDeclImpl(parser, genericDecl, parseInner);
        parser->PopScope();
        return genericDecl;
    }
    else
    {
        auto genericParent =
            parser->currentScope ? as<GenericDecl>(parser->currentScope->containerDecl) : nullptr;
        return parseInner(genericParent);
    }
}

static bool _isCountOfKeyword(Token const& token)
{
    return token.getTypeTag() == TokenType::Identifier && token.getLogicalSpelling() == "countof";
}

// Pack-count constraints use the built-in `countof(...)` form. A plain
// identifier named `countof` can still appear in an ordinary type constraint,
// so pack-count detection must require the following `(` before it takes over
// parsing from the existing generic-constraint fallback.
static bool _isCountOfCallStart(TokenReader reader)
{
    if (!_isCountOfKeyword(reader.peekToken()))
        return false;
    reader.advanceToken();
    return reader.peekTokenType() == TokenType::LParent;
}

static bool _isGenericWhereClauseBoundary(Token const& token)
{
    if (token.getTypeTag() == TokenType::EndOfFile || token.getTypeTag() == TokenType::LBrace ||
        token.getTypeTag() == TokenType::Semicolon)
    {
        return true;
    }
    return token.getTypeTag() == TokenType::Identifier && token.getLogicalSpelling() == "where";
}

static bool _isPackCountConstraintOperator(TokenType tokenType)
{
    switch (tokenType)
    {
    case TokenType::OpEql:
    case TokenType::OpNeq:
    case TokenType::OpGreater:
    case TokenType::OpGeq:
    case TokenType::OpLess:
    case TokenType::OpLeq:
        return true;
    default:
        return false;
    }
}

// Parse the `countof(Pack)` operand used by the pack-count generic constraint
// parser. The caller already consumed the `countof` token so the helper keeps
// the AST source location on that token while parsing only the parenthesized
// operand expression.
static CountOfExpr* _parsePackCountConstraintCountOfExpr(Parser* parser, Token const& countOfToken)
{
    auto countOfExpr = parser->astBuilder->create<CountOfExpr>();
    countOfExpr->loc = countOfToken.getLoc();
    countOfExpr->type = parser->astBuilder->getIntType();
    parser->ReadMatchingToken(TokenType::LParent);
    countOfExpr->value = parser->ParseExpression();
    parser->ReadMatchingToken(TokenType::RParent);
    return countOfExpr;
}

// Read and diagnose the comparison operator in `countof(Pack) == IntExpr`.
// Non-equality comparison tokens are consumed so semantic checking receives a
// single pack-count constraint node and the parser can continue at `IntExpr`.
static Token _readPackCountConstraintOperator(Parser* parser)
{
    auto opToken = parser->tokenReader.peekToken();
    if (_isPackCountConstraintOperator(opToken.getTypeTag()))
    {
        parser->ReadToken();
    }
    else
    {
        opToken = parser->ReadToken(TokenType::OpEql);
    }

    if (opToken.getTypeTag() != TokenType::OpEql)
    {
        parser->sink->diagnose(
            Diagnostics::VariadicPackCountConstraintRequiresEquality{.location = opToken.getLoc()});
    }
    return opToken;
}

// Look only inside the current `where` clause for `Expr == countof(Pack)`.
// The language accepts only `countof(Pack) == IntExpr`, but recognizing the
// reversed top-level form here lets the parser issue the orientation diagnostic
// before the existing type-constraint fallback interprets `Expr` as a type.
static bool _hasCountOfOnRightOfPackCountComparison(Parser* parser)
{
    TokenReader reader = parser->tokenReader;
    for (;;)
    {
        auto token = reader.peekToken();
        if (_isGenericWhereClauseBoundary(token))
            return false;

        if (_isPackCountConstraintOperator(token.getTypeTag()))
        {
            reader.advanceToken();
            return _isCountOfCallStart(reader);
        }

        SkipBalancedToken(&reader);
    }
}

// After diagnosing `Expr == countof(Pack)`, discard any remaining tokens that
// belong to the same clause, e.g. the `+ 1` in `N == countof(T) + 1`. The next
// `where`, `{`, or `;` is left unread for `maybeParseGenericConstraints` or the
// enclosing declaration parser.
static void _skipRestOfGenericWhereClause(Parser* parser)
{
    for (;;)
    {
        auto token = parser->tokenReader.peekToken();
        if (_isGenericWhereClauseBoundary(token))
            return;
        SkipBalancedToken(&parser->tokenReader);
    }
}

static void maybeParseGenericConstraints(Parser* parser, ContainerDecl* genericParent)
{
    if (!genericParent)
        return;

    // Pack-count constraints are a targeted generic-constraint spelling, not a
    // general boolean `where` expression. `maybeParseGenericConstraints`
    // accepts only `countof(Pack) == IntExpr`; clauses like `N == countof(T)`
    // are rejected here before the existing type/witness constraint parser sees
    // the left operand as an unrelated type constraint.
    Token whereToken;
    while (AdvanceIf(parser, "where", &whereToken))
    {
        bool optional = AdvanceIf(parser, "optional", &whereToken);

        Token nonEmptyToken;
        if (AdvanceIf(parser, "nonempty", &nonEmptyToken))
        {
            auto constraint = parser->astBuilder->create<NonEmptyPackConstraintDecl>();
            constraint->whereTokenLoc = whereToken.getLoc();
            constraint->loc = nonEmptyToken.getLoc();
            parser->ReadMatchingToken(TokenType::LParent);
            constraint->packExpr = parser->ParseExpression();
            parser->ReadMatchingToken(TokenType::RParent);
            if (optional)
            {
                addModifier(constraint, parser->astBuilder->create<OptionalConstraintModifier>());
            }
            AddMember(genericParent, constraint);
            continue;
        }

        Token countOfToken;
        if (_isCountOfCallStart(parser->tokenReader) && AdvanceIf(parser, "countof", &countOfToken))
        {
            auto constraint = parser->astBuilder->create<GenericVariadicPackCountConstraintDecl>();
            constraint->whereTokenLoc = whereToken.getLoc();
            constraint->loc = countOfToken.getLoc();
            auto leftCountOfExpr = _parsePackCountConstraintCountOfExpr(parser, countOfToken);
            constraint->packExpr = leftCountOfExpr->value;
            _readPackCountConstraintOperator(parser);
            constraint->expectedCountExpr = parser->ParseArgExpr();
            if (optional)
            {
                addModifier(constraint, parser->astBuilder->create<OptionalConstraintModifier>());
            }
            AddMember(genericParent, constraint);
            continue;
        }

        if (_hasCountOfOnRightOfPackCountComparison(parser))
        {
            parser->ParseExpression(Precedence::BitShift);
            auto opToken = parser->tokenReader.peekToken();
            if (_isPackCountConstraintOperator(opToken.getTypeTag()))
                parser->ReadToken();
            else
                parser->ReadToken(TokenType::OpEql);
            countOfToken = parser->ReadToken("countof");
            parser->sink->diagnose(Diagnostics::VariadicPackCountConstraintRequiresCountofOnLeft{
                .location = countOfToken.getLoc()});
            _parsePackCountConstraintCountOfExpr(parser, countOfToken);
            _skipRestOfGenericWhereClause(parser);
            continue;
        }

        Token hasDiffTypeInfoToken;
        if (AdvanceIf(parser, "__hasDiffTypeInfo", &hasDiffTypeInfoToken))
        {
            auto constraint = parser->astBuilder->create<HasDiffTypeInfoConstraintDecl>();
            constraint->whereTokenLoc = whereToken.getLoc();
            constraint->loc = hasDiffTypeInfoToken.getLoc();
            parser->ReadMatchingToken(TokenType::LParent);
            constraint->type = parser->ParseTypeExp();
            parser->ReadMatchingToken(TokenType::RParent);
            if (optional)
            {
                parser->sink->diagnose(Diagnostics::OptionalHasDiffTypeInfoConstraintIsInvalid{
                    .location = hasDiffTypeInfoToken.getLoc()});
            }
            AddMember(genericParent, constraint);
            continue;
        }

        auto subType = parser->ParseTypeExp();
        Token constraintToken;
        if (AdvanceIf(parser, TokenType::Colon, &constraintToken))
        {
            for (;;)
            {
                auto constraint = parser->astBuilder->create<GenericTypeConstraintDecl>();
                constraint->whereTokenLoc = whereToken.getLoc();
                constraint->loc = constraintToken.getLoc();
                constraint->sub = subType;
                constraint->sup = parser->ParseTypeExp();
                if (optional)
                {
                    addModifier(
                        constraint,
                        parser->astBuilder->create<OptionalConstraintModifier>());
                }
                AddMember(genericParent, constraint);
                if (!AdvanceIf(parser, TokenType::Comma))
                    break;
            }
        }
        else if (AdvanceIf(parser, TokenType::OpEql, &constraintToken))
        {
            auto constraint = parser->astBuilder->create<GenericTypeConstraintDecl>();
            constraint->whereTokenLoc = whereToken.getLoc();
            constraint->isEqualityConstraint = true;
            constraint->loc = constraintToken.getLoc();
            constraint->sub = subType;
            constraint->sup = parser->ParseTypeExp();
            if (optional)
            {
                addModifier(constraint, parser->astBuilder->create<OptionalConstraintModifier>());
            }
            AddMember(genericParent, constraint);
        }
        else if (AdvanceIf(parser, TokenType::LParent))
        {
            auto constraint = parser->astBuilder->create<TypeCoercionConstraintDecl>();
            constraint->whereTokenLoc = whereToken.getLoc();
            parser->FillPosition(constraint);
            constraint->toType = subType;
            constraint->fromType = parser->ParseTypeExp();
            parser->ReadToken(TokenType::RParent);
            if (AdvanceIf(parser, "implicit"))
            {
                addModifier(constraint, parser->astBuilder->create<ImplicitConversionModifier>());
            }
            AddMember(genericParent, constraint);
        }
    }
}

static NodeBase* parseGenericDecl(Parser* parser, void*)
{
    GenericDecl* decl = parser->astBuilder->create<GenericDecl>();
    parser->FillPosition(decl);
    parser->PushScope(decl);
    ParseGenericDeclImpl(
        parser,
        decl,
        [=](GenericDecl* genDecl) { return ParseSingleDecl(parser, genDecl); });
    parser->PopScope();
    return decl;
}

static void parseParameterList(Parser* parser, ContainerDecl* decl)
{
    parser->ReadToken(TokenType::LParent);

    // Allow a declaration to use the keyword `void` for a parameter list,
    // since that was required in ancient C, and continues to be supported
    // in a bunch of its derivatives even if it is a Bad Design Choice
    //
    // TODO: conditionalize this so we don't keep this around for "pure"
    // Slang code
    if (parser->LookAheadToken("void") && parser->LookAheadToken(TokenType::RParent, 1))
    {
        parser->ReadToken("void");
        parser->ReadToken(TokenType::RParent);
        return;
    }

    while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
    {
        AddMember(decl, parser->ParseParameter());
        if (AdvanceIf(parser, TokenType::RParent))
            break;
        parser->ReadToken(TokenType::Comma);
    }
}

// systematically replace all scopes in an expression tree
class ReplaceScopeVisitor : public ExprVisitor<ReplaceScopeVisitor>
{
public:
    Scope* scope = nullptr;

    void visitDeclRefExpr(DeclRefExpr* expr) { expr->scope = scope; }
    void visitGenericAppExpr(GenericAppExpr* expr)
    {
        dispatch(expr->functionExpr);
        for (auto arg : expr->arguments)
            dispatch(arg);
    }
    void visitIndexExpr(IndexExpr* expr)
    {
        dispatch(expr->baseExpression);
        for (auto arg : expr->indexExprs)
            dispatch(arg);
    }
    void visitExpandExpr(ExpandExpr* expr) { dispatch(expr->baseExpr); }
    void visitEachExpr(EachExpr* expr) { dispatch(expr->baseExpr); }
    void visitFirstExpr(FirstExpr* expr) { dispatch(expr->value); }
    void visitLastExpr(LastExpr* expr) { dispatch(expr->value); }
    void visitTrimFirstExpr(TrimFirstExpr* expr) { dispatch(expr->value); }
    void visitTrimLastExpr(TrimLastExpr* expr) { dispatch(expr->value); }
    void visitParenExpr(ParenExpr* expr) { dispatch(expr->base); }
    void visitTupleExpr(TupleExpr* expr)
    {
        for (auto elem : expr->elements)
            dispatch(elem);
    }
    void visitSharedTypeExpr(SharedTypeExpr* expr)
    {
        if (expr->base.exp)
            dispatch(expr->base.exp);
    }
    void visitHLSLUnsignedTypeExpr(HLSLUnsignedTypeExpr*) {}
    void visitModifiedTypeExpr(ModifiedTypeExpr* expr)
    {
        if (expr->base.exp)
            dispatch(expr->base.exp);
    }
    void visitPointerTypeExpr(PointerTypeExpr* expr)
    {
        if (expr->base.exp)
            dispatch(expr->base.exp);
    }
    void visitFuncTypeExpr(FuncTypeExpr* expr)
    {
        for (auto& param : expr->parameters)
            if (param.exp)
                dispatch(param.exp);
        if (expr->result.exp)
            dispatch(expr->result.exp);
    }
    void visitTupleTypeExpr(TupleTypeExpr* expr)
    {
        for (auto& member : expr->members)
            if (member.exp)
                dispatch(member.exp);
    }
    void visitShapePackTransformExpr(ShapePackTransformExpr* expr)
    {
        for (auto arg : expr->args)
            if (arg)
                dispatch(arg);
    }
    void visitPackBranchTypeExpr(PackBranchTypeExpr* expr)
    {
        if (expr->packOperand.exp)
            dispatch(expr->packOperand.exp);
        if (expr->emptyType.exp)
            dispatch(expr->emptyType.exp);
        if (expr->nonEmptyType.exp)
            dispatch(expr->nonEmptyType.exp);
    }
    void visitMemberExpr(MemberExpr* expr)
    {
        dispatch(expr->baseExpression);
        expr->scope = scope;
    }
    void visitStaticMemberExpr(StaticMemberExpr* expr)
    {
        dispatch(expr->baseExpression);
        expr->scope = scope;
    }
    void visitAppExprBase(AppExprBase* expr)
    {
        dispatch(expr->functionExpr);
        for (auto arg : expr->arguments)
            dispatch(arg);
    }
    void visitIsTypeExpr(IsTypeExpr* expr)
    {
        if (expr->typeExpr.exp)
            dispatch(expr->typeExpr.exp);
    }
    void visitAsTypeExpr(AsTypeExpr* expr)
    {
        if (expr->typeExpr)
            dispatch(expr->typeExpr);
    }
    void visitSizeOfLikeExpr(SizeOfLikeExpr* expr)
    {
        if (expr->value)
            dispatch(expr->value);
        if (expr->dataLayout)
            dispatch(expr->dataLayout);
    }
    void visitFloatBitCastExpr(FloatBitCastExpr* expr)
    {
        if (expr->value)
            dispatch(expr->value);
    }
    void visitExpr(Expr* /*expr*/) {}
    void visitMakeGraphicsPipelineExpr(MakeGraphicsPipelineExpr* expr)
    {
        dispatch(expr->baseFunction);
        dispatch(expr->fragmentFunction);
        dispatch(expr->settings);
    }
    void visitRayPipelineCallExpr(RayPipelineCallExpr* expr)
    {
        dispatch(expr->baseFunction);
        if (expr->anyHitFunction)
            dispatch(expr->anyHitFunction);
        if (expr->intersectionFunction)
            dispatch(expr->intersectionFunction);
        if (expr->payloadTypeExpr.exp)
            dispatch(expr->payloadTypeExpr.exp);
        if (expr->attributeTypeExpr.exp)
            dispatch(expr->attributeTypeExpr.exp);
        if (expr->pipeline)
            dispatch(expr->pipeline);
        if (expr->geometrySlot)
            dispatch(expr->geometrySlot);
        if (expr->raySlot)
            dispatch(expr->raySlot);
        if (expr->extent)
            dispatch(expr->extent);
        if (expr->maxRecursion)
            dispatch(expr->maxRecursion);
    }
};

/// Parse an optional body statement for a declaration that can have a body.
static Stmt* parseOptBody(Parser* parser)
{
    if (auto semiColonToken = parser->tokenReader.advanceIf<SemicolonToken>())
    {
        // empty body
        // if we see a `{` after a `;`, it is very likely an user error to
        // have the `;`, so we will provide a better diagnostic for it.
        if (peekTokenType(parser) == TokenType::LBrace)
        {
            parser->sink->diagnose(
                Diagnostics::UnexpectedBodyAfterSemicolon{.location = semiColonToken.getLoc()});

            // Fall through to parse the block stmt.
        }
        else
        {
            return nullptr;
        }
    }

    // If we are at the initial parsing stage, just collect the tokens
    // without actually parsing them.
    if (peekTokenType(parser) != TokenType::LBrace)
    {
        return parser->parseBlockStatement();
    }
    auto unparsedStmt = parser->astBuilder->create<UnparsedStmt>();
    unparsedStmt->currentScope = parser->currentScope;
    unparsedStmt->outerScope = parser->outerScope;
    unparsedStmt->sourceLanguage = parser->getSourceLanguage();
    parser->FillPosition(unparsedStmt);
    List<Token>& tokens = unparsedStmt->tokens;
    int braceDepth = 0;
    for (;;)
    {
        auto token = parser->ReadToken();
        if (token.getTypeTag() == TokenType::EndOfFile)
        {
            break;
        }
        if (token.getTypeTag() == TokenType::LBrace)
        {
            braceDepth++;
        }
        else if (token.getTypeTag() == TokenType::RBrace)
        {
            braceDepth--;
        }
        tokens.add(token);
        if (braceDepth == 0)
        {
            break;
        }
    }
    tokens.add(parser->astBuilder->getTokenPool()->createEndOfFile(parser->tokenReader.peekLoc()));
    return unparsedStmt;
}


// Parse an optional `: Base1, Base2, ...` constraint clause for `decl`.
//
// The constraint subject is derived from `decl` (the constrained entity), but
// the resulting `GenericTypeConstraintDecl`s are added to `constraintTarget`.
// For most decls these are the same. For an `associatedtype` declared in an
// interface, `constraintTarget` is the enclosing interface, so that the
// constraint becomes an interface-level requirement (a sibling of the
// associated type) -- the same representation as a `__constraint` declaration.
// This unifies how constraints declared on a base interface's associated type
// and on a derived interface are handled.
static void parseOptionalGenericConstraints(
    Parser* parser,
    ContainerDecl* decl,
    ContainerDecl* constraintTarget = nullptr)
{
    if (!constraintTarget)
        constraintTarget = decl;
    if (AdvanceIf(parser, TokenType::Colon))
    {
        do
        {
            GenericTypeConstraintDecl* paramConstraint =
                parser->astBuilder->create<GenericTypeConstraintDecl>();
            parser->FillPosition(paramConstraint);

            // substitution needs to be filled during check
            Type* paramType = nullptr;
            if (as<GenericTypeParamDeclBase>(decl) || as<FuncDecl>(decl) ||
                as<GlobalGenericParamDecl>(decl))
            {
                paramType = DeclRefType::create(parser->astBuilder, DeclRef<Decl>(decl));

                SharedTypeExpr* typeExpr = parser->astBuilder->create<SharedTypeExpr>();
                typeExpr->loc = decl->loc;
                typeExpr->base.type = paramType;
                typeExpr->type = QualType(parser->astBuilder->getTypeType(paramType));

                paramConstraint->sub = TypeExp(typeExpr);
            }
            else if (as<AssocTypeDecl>(decl))
            {
                auto varExpr = parser->astBuilder->create<VarExpr>();
                varExpr->scope = parser->currentScope;
                varExpr->name = decl->getName();
                paramConstraint->sub.exp = varExpr;
            }

            paramConstraint->sup = parser->ParseTypeExp();
            AddMember(constraintTarget, paramConstraint);
        } while (AdvanceIf(parser, TokenType::Comma));
    }
}

/// Parses an optional C++-style `const` after a `FuncDecl` parameter list.
///
/// Attaches a receiver-mode modifier to `decl` when `const` follows its parameter list.
/// Constructors and accessors do not accept trailing `const`.
static void parseOptionalCppStyleTrailingReceiverParamConstModifier(Parser* parser, FuncDecl* decl)
{
    Token constToken;
    if (!AdvanceIf(parser, "const", &constToken))
        return;

    // We use a distinct modifier because prefix `const` qualifies a variable rather than a
    // method's receiver. For example, `int read() const` has a nonmutating receiver.
    auto modifier = parser->astBuilder->create<CppStyleTrailingReceiverParamConstModifier>();
    modifier->keywordName = constToken.getName();
    modifier->loc = constToken.getLoc();
    addModifier(decl, modifier);
}

static void parseOptionalInheritanceClause(Parser* parser, ContainerDecl* decl)
{
    if (AdvanceIf(parser, TokenType::Colon))
    {
        do
        {
            auto base = parser->ParseTypeExp();

            auto inheritanceDecl = parser->astBuilder->create<InheritanceDecl>();
            inheritanceDecl->loc = base.exp->loc;
            inheritanceDecl->nameAndLoc.name = getName(parser, "$inheritance");
            inheritanceDecl->base = base;

            AddMember(decl, inheritanceDecl);

            if (parser->pendingModifiers->hasModifier<ExternModifier>())
                addModifier(inheritanceDecl, parser->astBuilder->create<ExternModifier>());

        } while (AdvanceIf(parser, TokenType::Comma));
    }
}

/// Complete parsing of a function using traditional (C-like) declarator syntax
static Decl* parseTraditionalFuncDecl(Parser* parser, DeclaratorInfo const& declaratorInfo)
{
    FuncDecl* decl = parser->astBuilder->create<FuncDecl>();
    parser->FillPosition(decl);
    decl->loc = declaratorInfo.nameAndLoc.loc;
    decl->nameAndLoc = declaratorInfo.nameAndLoc;

    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            // HACK: The return type of the function will already have been
            // parsed in a scope that didn't include the function's generic
            // parameters.
            //
            // We will use a visitor here to try and replace the scope associated
            // with any name expressiosn in the reuslt type.
            //
            // TODO: This should be fixed by not associating scopes with
            // such expressions at parse time, and instead pushing down scopes
            // as part of the state during semantic checking.
            //
            ReplaceScopeVisitor replaceScopeVisitor;
            replaceScopeVisitor.scope = parser->currentScope;
            replaceScopeVisitor.dispatch(declaratorInfo.typeSpec);

            decl->returnType = TypeExp(declaratorInfo.typeSpec);

            parser->PushScope(decl);

            parseParameterList(parser, decl);
            parseOptionalCppStyleTrailingReceiverParamConstModifier(parser, decl);

            if (AdvanceIf(parser, "throws"))
            {
                decl->errorType = parser->ParseTypeExp();
            }
            _parseOptSemantics(parser, decl);
            // TODO: Fix this (make sure semantics can also be
            // parsed)
            //
            // parseOptionalInheritanceClause(parser, decl);

            auto funcScope = parser->currentScope;
            parser->PopScope();

            // TODO: Need to figure out how to parse interface requirements constraints as
            // constraints & regular function constraints as inheritance decls.
            //
            // parseOptionalGenericConstraints(parser, decl);       // Parse ":"
            maybeParseGenericConstraints(parser, genericParent); // Parse "where"
            parser->PushScope(funcScope);

            decl->body = parseOptBody(parser);
            if (auto blockStmt = as<BlockStmt>(decl->body))
                decl->closingSourceLoc = blockStmt->closingSourceLoc;
            else if (auto unparsedStmt = as<UnparsedStmt>(decl->body))
            {
                if (unparsedStmt->tokens.getCount())
                    decl->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
            }
            parser->PopScope();

            return decl;
        });
}

static VarDeclBase* CreateVarDeclForContext(ASTBuilder* astBuilder, ContainerDecl* containerDecl)
{
    if (as<CallableDecl>(containerDecl))
    {
        // Function parameters always use their dedicated syntax class.
        //
        return astBuilder->create<ParamDecl>();
    }
    else
    {
        // Globals, locals, and member variables all use the same syntax class.
        //
        return astBuilder->create<VarDecl>();
    }
}

// Add modifiers to the end of the modifier list for a declaration
static void _addModifiers(Decl* decl, Modifiers const& modifiers)
{
    if (!modifiers.first)
        return;

    Modifier** link = &decl->modifiers.first;
    while (*link)
    {
        link = &(*link)->next;
    }
    *link = modifiers.first;
}

static Name* generateName(Parser* parser, String const& base)
{
    // TODO: somehow mangle the name to avoid clashes
    return getName(parser, "SLANG_" + base);
}

static Name* generateName(Parser* parser)
{
    return generateName(parser, "anonymous_" + String(parser->anonymousCounter++));
}


// Set up a variable declaration based on what we saw in its declarator...
static void CompleteVarDecl(Parser* parser, VarDeclBase* decl, DeclaratorInfo const& declaratorInfo)
{
    parser->FillPosition(decl);

    if (!declaratorInfo.nameAndLoc.name)
    {
        // HACK(tfoley): we always give a name, even if the declarator didn't include one... :(
        decl->nameAndLoc = NameLoc(generateName(parser));
    }
    else
    {
        decl->loc = declaratorInfo.nameAndLoc.loc;
        decl->nameAndLoc = declaratorInfo.nameAndLoc;
    }
    decl->type = TypeExp(declaratorInfo.typeSpec);

    _addModifiers(decl, declaratorInfo.semantics);

    decl->initExpr = declaratorInfo.initializer;
}

typedef unsigned int DeclaratorParseOptions;
enum
{
    kDeclaratorParseOptions_None = 0,
    kDeclaratorParseOption_AllowEmpty = 1 << 0
};

static RefPtr<Declarator> parseDeclarator(Parser* parser, DeclaratorParseOptions options);

// Returns true if `name` is a type-introducing keyword that is problematic to
// use as the name of a variable, parameter, or field.
//
// This is deliberately *very* conservative. Slang makes almost all keywords
// contextual so that they can be shadowed by user-defined names: things like
// `triangle`, `sample`, `point`, and even most declaration keywords (`func`,
// `let`, `var`, `interface`, `extension`, `import`, ...) work perfectly well as
// ordinary identifiers and must keep doing so. The keywords below are different:
// the parser treats them as the start of a type specifier, so using one as a
// name leads to surprising failures — most notably a statement-leading use such
// as `struct = ...;` is parsed as a (malformed) declaration rather than an
// assignment, so the name cannot be referenced there at all. We warn rather than
// error because the name is still usable in some expression contexts.
static bool isReservedKeywordName(const UnownedStringSlice& name)
{
    static const char* const kReservedKeywordNames[] = {
        "struct",
        "class",
        "enum",
        "typealias",
        "typedef",
    };
    for (auto keyword : kReservedKeywordNames)
    {
        if (name == UnownedStringSlice(keyword))
            return true;
    }
    return false;
}

// Emit a warning if the just-parsed declarator name is a reserved keyword that
// would be impossible to reference. See `isReservedKeywordName`.
static void maybeDiagnoseKeywordUsedAsName(Parser* parser, const NameLoc& nameAndLoc)
{
    if (!nameAndLoc.name)
        return;
    if (isReservedKeywordName(getUnownedStringSliceText(nameAndLoc.name)))
    {
        parser->sink->diagnose(
            Diagnostics::KeywordUsedAsName{.name = nameAndLoc.name, .location = nameAndLoc.loc});
    }
}

static RefPtr<Declarator> parseDirectAbstractDeclarator(
    Parser* parser,
    DeclaratorParseOptions options)
{
    RefPtr<Declarator> declarator;
    switch (parser->tokenReader.peekTokenType())
    {
    case TokenType::Identifier:
    case TokenType::CompletionRequest:
        {
            // A valid `operator <op>` name is only legal when this declarator
            // turns out to be a function. Remember whether `ParseDeclName`
            // actually parsed a valid operator name so `UnwrapDeclarator` can
            // reject it for any non-function declaration. A malformed
            // `operator <garbage>` already reports `InvalidOperator`, so it is
            // not flagged again.
            auto nameDeclarator = new NameDeclarator();
            nameDeclarator->flavor = Declarator::Flavor::name;
            nameDeclarator->nameAndLoc = ParseDeclName(parser, &nameDeclarator->isOperatorName);
            maybeDiagnoseKeywordUsedAsName(parser, nameDeclarator->nameAndLoc);
            declarator = nameDeclarator;
        }
        break;

    case TokenType::LParent:
        {
            // Note(tfoley): This is a point where disambiguation is required.
            // We could be looking at an abstract declarator for a function-type
            // parameter:
            //
            //     void F( int(int) );
            //
            // Or we could be looking at the use of parenthesese in an ordinary
            // declarator:
            //
            //     void (*f)(int);
            //
            // The difference really doesn't matter right now, but we err in
            // the direction of assuming the second case.
            //
            // TODO: We should consider just not supporting this case at all,
            // since it can't come up in current Slang (no pointer or function-type
            // support), and we might be able to introduce alternative syntax
            // to get around these issues when those features come online.
            //
            parser->ReadToken(TokenType::LParent);
            declarator = parseDeclarator(parser, options);
            parser->ReadMatchingToken(TokenType::RParent);
        }
        break;
    default:
        if (options & kDeclaratorParseOption_AllowEmpty)
        {
            // an empty declarator is allowed
        }
        else
        {
            // If an empty declarator is not allowed, then we
            // will give the user an error message saying that
            // an identifier was expected.
            //
            expectIdentifier(parser);
        }
        return nullptr;
    }

    // postifx additions
    for (;;)
    {
        switch (parser->tokenReader.peekTokenType())
        {
        case TokenType::LBracket:
            {
                auto arrayDeclarator = new ArrayDeclarator();
                arrayDeclarator->openBracketLoc = parser->tokenReader.peekLoc();
                arrayDeclarator->flavor = Declarator::Flavor::Array;
                arrayDeclarator->inner = declarator;

                parser->ReadToken(TokenType::LBracket);
                if (parser->tokenReader.peekTokenType() != TokenType::RBracket)
                {
                    arrayDeclarator->elementCountExpr = parser->ParseExpression();
                }
                parser->ReadToken(TokenType::RBracket);

                declarator = arrayDeclarator;
                continue;
            }

        case TokenType::LParent:
            break;

        case TokenType::OpLess:
            {
                if (parser->options.enableEffectAnnotations)
                {
                    // If we are in a context where effect annotations are allowed,
                    // then we need to disambiguate the content after "<" to see if it
                    // should be parsed as an annotation or generic argument list.
                    // If we can determine the content inside a `<>` is an annotation,
                    // we will skip the tokens inside the angle brackets.
                    //
                    if (parser->tokenReader.peekTokenType() == TokenType::OpLess)
                    {
                        if (parser->LookAheadToken("let", 1))
                        {
                            // If we see `<let` then we are looking at a generic arg list.
                        }
                        else if (parser->LookAheadToken(":", 2))
                        {
                            // If we see a "< xxx :", we can also parse it as a generic arg list.
                        }
                        else
                        {
                            // Otherwise, we may be looking at an effect annotation.
                            // For now we just skip tokens until we see `>`, if we see any `;` in
                            // between, we can conclude that this is an annotation.
                            TokenReader tempReader = parser->tokenReader;
                            bool foundSemicolon = false;
                            while (tempReader.peekTokenType() != TokenType::OpGreater &&
                                   tempReader.peekTokenType() != TokenType::EndOfFile)
                            {
                                if (tempReader.peekTokenType() == TokenType::Semicolon)
                                    foundSemicolon = true;
                                tempReader.advanceToken();
                            }
                            if (foundSemicolon)
                            {
                                parser->tokenReader = tempReader;
                                parser->ReadToken(TokenType::OpGreater);
                            }
                        }
                    }
                }
            }
            break;
        default:
            break;
        }

        break;
    }

    return declarator;
}

// Parse a declarator (or at least as much of one as we support)
static RefPtr<Declarator> parseDeclarator(Parser* parser, DeclaratorParseOptions options)
{
    if (parser->tokenReader.peekTokenType() == TokenType::OpMul)
    {
        auto ptrDeclarator = new PointerDeclarator();
        ptrDeclarator->starLoc = parser->tokenReader.peekLoc();
        ptrDeclarator->flavor = Declarator::Flavor::Pointer;

        parser->ReadToken(TokenType::OpMul);

        // TODO(tfoley): allow qualifiers like `const` here?

        ptrDeclarator->inner = parseDeclarator(parser, options);
        return ptrDeclarator;
    }
    else
    {
        return parseDirectAbstractDeclarator(parser, options);
    }
}

// A declarator plus optional semantics and initializer
struct InitDeclarator
{
    RefPtr<Declarator> declarator;
    Modifiers semantics;
    Expr* initializer = nullptr;
};

// Parse a declarator plus optional semantics
static InitDeclarator parseSemanticDeclarator(Parser* parser, DeclaratorParseOptions options)
{
    InitDeclarator result;
    result.declarator = parseDeclarator(parser, options);
    result.semantics = _parseOptSemantics(parser);
    return result;
}

// Parse a declarator plus optional semantics and initializer
static InitDeclarator parseInitDeclarator(Parser* parser, DeclaratorParseOptions options)
{
    InitDeclarator result = parseSemanticDeclarator(parser, options);
    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        result.initializer = parser->ParseInitExpr();
    }
    return result;
}

// Fold a parsed declarator's pointer/array suffixes onto the base type in `ioInfo->typeSpec` and
// copy out its name. This is the single point every C-style declarator (variable, parameter,
// typedef, property, and function) passes through on its way to a declaration, so it is where the
// `operator <op>` name rule is enforced: an operator name is only legal for a function, so unless
// `allowOperatorName` is set (only the traditional-function branch opts in), an operator-named
// declarator is diagnosed here. Enforcing at this one chokepoint means the variable, parameter,
// typedef, and property cases are all rejected by construction, with no per-kind check to keep in
// sync.
static void UnwrapDeclarator(
    Parser* parser,
    RefPtr<Declarator> declarator,
    DeclaratorInfo* ioInfo,
    bool allowOperatorName = false)
{
    auto astBuilder = parser->astBuilder;
    while (declarator)
    {
        switch (declarator->flavor)
        {
        case Declarator::Flavor::name:
            {
                auto nameDeclarator = (NameDeclarator*)declarator.Ptr();
                ioInfo->nameAndLoc = nameDeclarator->nameAndLoc;
                if (nameDeclarator->isOperatorName && !allowOperatorName)
                {
                    parser->sink->diagnose(Diagnostics::OperatorNameOnNonFunction{
                        .location = nameDeclarator->nameAndLoc.loc});
                }
                return;
            }
            break;

        case Declarator::Flavor::Pointer:
            {
                auto ptrDeclarator = (PointerDeclarator*)declarator.Ptr();
                auto ptrTypeExpr = astBuilder->create<PointerTypeExpr>();
                ptrTypeExpr->loc = ptrDeclarator->starLoc;
                ptrTypeExpr->base.exp = ioInfo->typeSpec;
                ioInfo->typeSpec = ptrTypeExpr;

                declarator = ptrDeclarator->inner;
            }
            break;

        case Declarator::Flavor::Array:
            {
                // TODO(tfoley): we don't support pointers for now
                auto arrayDeclarator = (ArrayDeclarator*)declarator.Ptr();

                auto arrayTypeExpr = astBuilder->create<IndexExpr>();
                arrayTypeExpr->loc = arrayDeclarator->openBracketLoc;
                arrayTypeExpr->baseExpression = ioInfo->typeSpec;
                if (arrayDeclarator->elementCountExpr)
                    arrayTypeExpr->indexExprs.add(arrayDeclarator->elementCountExpr);
                ioInfo->typeSpec = arrayTypeExpr;

                declarator = arrayDeclarator->inner;
            }
            break;

        default:
            SLANG_UNREACHABLE("all cases handled");
            break;
        }
    }
}

static void UnwrapDeclarator(
    Parser* parser,
    InitDeclarator const& initDeclarator,
    DeclaratorInfo* ioInfo,
    bool allowOperatorName = false)
{
    UnwrapDeclarator(parser, initDeclarator.declarator, ioInfo, allowOperatorName);
    ioInfo->semantics = initDeclarator.semantics;
    ioInfo->initializer = initDeclarator.initializer;
}

// Either a single declaration, or a group of them.
//
// Completing a declaration (`CompleteDecl`) attaches its modifiers and adds it
// to its container, which makes it visible to parser-time lookups such as the
// one that decides what `j <` means, in both parsing stages. A single
// declaration is left for the caller to complete. Each member of a group is
// completed as soon as it joins the group, so that it is visible to the
// declarators parsed after it, as in `int j = buf[0], k = j < 2;`.
struct DeclGroupBuilder
{
    DeclGroupBuilder(
        Parser* parser,
        ContainerDecl* containerDecl,
        Modifiers modifiers,
        SourceLoc startPosition)
        : parser(parser)
        , containerDecl(containerDecl)
        , modifiers(modifiers)
        , startPosition(startPosition)
    {
    }

    Parser* parser;
    ContainerDecl* containerDecl;
    Modifiers modifiers;
    SourceLoc startPosition;
    Decl* decl = nullptr;
    DeclGroup* group = nullptr;

    // Add a new declaration to the potential group
    void addDecl(Decl* newDecl)
    {
        SLANG_ASSERT(newDecl);

        if (decl)
            beginGroup();

        if (group)
            addToGroup(newDecl);
        else
            decl = newDecl;
    }

    void beginGroup()
    {
        if (group)
            return;
        SLANG_ASSERT(decl);

        group = parser->astBuilder->create<DeclGroup>();
        group->loc = startPosition;

        // Every member of the group gets the same modifiers, so we mark where
        // the shared modifiers start, letting later passes tell them apart
        // from the modifiers specific to a single declaration.
        auto sharedModifiers = parser->astBuilder->create<SharedModifiers>();
        sharedModifiers->next = modifiers.first;
        modifiers.first = sharedModifiers;

        addToGroup(decl);
        decl = nullptr;
    }

    DeclBase* getResult()
    {
        if (group)
            return group;
        return decl;
    }

private:
    void addToGroup(Decl* newDecl)
    {
        group->decls.add(newDecl);
        CompleteDecl(parser, newDecl, containerDecl, modifiers, nullptr);
    }
};

// Create a type expression that will refer to the given declaration
static Expr* createDeclRefType(Parser* parser, Decl* decl)
{
    // For now we just construct an expression that
    // will look up the given declaration by name.
    //
    // TODO: do this better, e.g. by filling in the `declRef` field directly

    auto expr = parser->astBuilder->create<VarExpr>();
    expr->scope = parser->currentScope;
    expr->loc = decl->getNameLoc();
    expr->name = decl->getName();
    return expr;
}

// Representation for a parsed type specifier, which might
// include a declaration (e.g., of a `struct` type)
struct TypeSpec
{
    // If the type-spec declared something, then put it here
    Decl* decl = nullptr;

    // Put the resulting expression (which should evaluate to a type) here
    Expr* expr = nullptr;
};

/// Consumes a closing angle bracket, splitting a nested generic's >> token when necessary.
static void parseGenericClose(Parser* parser)
{
    if (auto rightShift = parser->tokenReader.peekToken().as<OpRshToken>())
    {
        auto replacement = rightShift.getPool()->splitRightShift(rightShift);
        parser->tokenReader.replaceLookaheadToken(replacement);
    }
    else if (parser->LookAheadToken(TokenType::OpGreater))
        parser->ReadToken(TokenType::OpGreater);
    else
        parser->sink->diagnose(Diagnostics::TokenTypeExpected{
            .tokenType = "'>'",
            .location = parser->tokenReader.peekToken().getLoc()});
}

/// Parses a `<...>` generic argument list into `genericApp`, leaving its `functionExpr` alone.
static void parseGenericAppArgs(Parser* parser, GenericAppExpr* genericApp)
{
    auto opLess = parser->ReadToken(TokenType::OpLess);
    genericApp->argumentDelimeterLocs.add(opLess.getLoc());
    parser->genericDepth++;

    for (;;)
    {
        if (parser->LookAheadToken(TokenType::OpGreater) ||
            parser->LookAheadToken(TokenType::OpRsh))
            break;
        genericApp->arguments.add(_parseGenericArg(parser));
        if (parser->LookAheadToken(TokenType::Comma))
        {
            auto commaToken = parser->ReadToken(TokenType::Comma);
            genericApp->argumentDelimeterLocs.add(commaToken.getLoc());
        }
        else
        {
            break;
        }
    }
    genericApp->argumentDelimeterLocs.add(parser->tokenReader.peekLoc());
    parser->genericDepth--;

    parseGenericClose(parser);
}

static Expr* parseGenericApp(Parser* parser, Expr* base)
{
    GenericAppExpr* genericApp = parser->astBuilder->create<GenericAppExpr>();

    genericApp->loc = base->loc;
    genericApp->functionExpr = base;
    parseGenericAppArgs(parser, genericApp);
    return genericApp;
}

static bool isGenericName(Parser* parser, Name* name)
{
    auto lookupResult = lookUp(
        parser->astBuilder,
        nullptr, // no semantics visitor available yet
        name,
        parser->currentScope);
    if (!lookupResult.isValid() || lookupResult.isOverloaded())
        return false;

    return lookupResult.item.declRef.is<GenericDecl>();
}

enum class BaseGenericKind
{
    Unknown,
    Generic,
    NonGeneric,
};

static Expr* tryParseGenericApp(Parser* parser, Expr* base)
{
    Name* baseName = nullptr;
    BaseGenericKind baseKind = BaseGenericKind::Unknown;
    if (parser->semanticsVisitor)
    {
        // If we have access to a semantic visitor, we can check the base
        // and see if it refers to a generic.
        auto checkedBase = parser->semanticsVisitor->CheckTerm(base);
        // Calling a member on an interface value first opens the value into a temporary, so the
        // checked base comes back wrapped in `LetExpr` nodes that bind those temporaries. We
        // look through them to decide whether the member itself is generic.
        Expr* checkedInner = SemanticsContext::ExprLocalScope::skipBindings(checkedBase);
        if (auto declRefExpr = as<DeclRefExpr>(checkedInner))
        {
            if (declRefExpr->declRef.is<GenericDecl>())
            {
                baseKind = BaseGenericKind::Generic;
            }
            else if (
                declRefExpr->declRef.is<FunctionDeclBase>() ||
                declRefExpr->declRef.is<AggTypeDeclBase>())
            {
                // If declref is a function or type, even if it is not a generic,
                // we should parse the `<` as a generic application for better error
                // messages. This is because functions or types can never precede a
                // `<` in valid Slang code, and it is more likely that the user assumed
                // the function or type is generic by mistake.
                //
                baseKind = BaseGenericKind::Generic;
            }
            else
            {
                baseKind = BaseGenericKind::NonGeneric;
            }
        }
        else if (auto overloadedExpr = as<OverloadedExpr>(checkedInner))
        {
            baseKind = BaseGenericKind::NonGeneric;
            for (auto candidate : overloadedExpr->lookupResult2)
            {
                if (candidate.declRef.is<GenericDecl>() ||
                    candidate.declRef.is<FunctionDeclBase>() ||
                    candidate.declRef.is<AggTypeDeclBase>())
                {
                    baseKind = BaseGenericKind::Generic;
                    break;
                }
            }
        }
        else if (as<DeclRefType>(checkedBase->type.type))
        {
            // An expression whose checked type is a `DeclRefType` is a value, such as a swizzle
            // (`uv.y`) or tuple element (`t._0`), and a value takes no generic arguments. An
            // expression that names a type, namespace, function, generic or overload set has a
            // kind-like type that is not a `DeclRefType`, and a wrapper such as the `LetExpr`
            // that `_CheckTerm` adds for temporaries takes the type of its body.
            baseKind = BaseGenericKind::NonGeneric;
        }

        // Once the kind is decided, we reuse the checked expression instead of checking the base
        // again. Checking a `MemberExpr` updates the node in place (its base is dereferenced or
        // opened), so a second check could apply `->` to a non-pointer. The `LetExpr` bindings
        // are kept as well: without them an opened base refers to a temporary that no longer
        // aliases the original value, and writes through it are lost.
        if (as<MemberExpr>(base) && baseKind != BaseGenericKind::Unknown)
        {
            base = checkedBase;
        }
    }
    else
    {
        // Without a semantic visitor, we fallback to a more simplistic lookup
        // and guessing.
        if (auto varExpr = as<VarExpr>(base))
            baseName = varExpr->name;
        // if base is a known generics, parse as generics
        if (baseName && isGenericName(parser, baseName))
            baseKind = BaseGenericKind::Generic;
    }

    // If base is known to be a generic, just parse as generic app.
    if (baseKind == BaseGenericKind::Generic)
        return parseGenericApp(parser, base);

    // If base is known to be non-generic, just return base.
    if (baseKind == BaseGenericKind::NonGeneric)
        return base;

    // otherwise, we speculate as generics, and fallback to comparison when parsing failed
    TokenSpan tokenSpan;
    tokenSpan.m_begin = parser->tokenReader.m_cursor;
    tokenSpan.m_end = parser->tokenReader.m_end;

    // Setup without diagnostic lexer, or SourceLocationLine output
    // as this sink is just to *try* generic application
    DiagnosticSink newSink(parser->sink->getSourceManager(), nullptr);

    Parser newParser(*parser);
    newParser.sink = &newSink;

    /* auto speculateParseRs = */ parseGenericApp(&newParser, base);

    if (newSink.getErrorCount() == 0)
    {
        // disambiguate based on FOLLOW set
        switch (peekTokenType(&newParser))
        {
        case TokenType::Scope:
        case TokenType::Dot:
        case TokenType::LParent:
        case TokenType::RParent:
        case TokenType::LBracket:
        case TokenType::RBracket:
        case TokenType::Colon:
        case TokenType::Comma:
        case TokenType::QuestionMark:
        case TokenType::Semicolon:
        case TokenType::OpEql:
        case TokenType::OpNeq:
        case TokenType::OpGreater:
        case TokenType::OpRsh:
        case TokenType::EndOfFile:
            {
                return parseGenericApp(parser, base);
            }
        }
    }
    return base;
}
static Expr* parseMemberType(Parser* parser, Expr* base, SourceLoc opLoc)
{
    // When called the :: or . have been consumed, so don't need to consume here.

    MemberExpr* memberExpr = parser->astBuilder->create<MemberExpr>();
    memberExpr->memberOperatorLoc = opLoc;
    parser->FillPosition(memberExpr);
    memberExpr->baseExpression = base;
    memberExpr->name = expectIdentifier(parser).name;
    return memberExpr;
}
static Expr* parseStaticMemberType(Parser* parser, Expr* base, SourceLoc opLoc)
{
    // When called the :: or . have been consumed, so don't need to consume here.

    StaticMemberExpr* memberExpr = parser->astBuilder->create<StaticMemberExpr>();
    memberExpr->memberOperatorLoc = opLoc;
    parser->FillPosition(memberExpr);
    memberExpr->baseExpression = base;
    memberExpr->name = expectIdentifier(parser).name;
    return memberExpr;
}

// Parse array type suffixes of the form `[]` or `[elementCount]`.
static Expr* parseBracketTypeSuffix(Parser* parser, Expr* inTypeExpr)
{
    auto typeExpr = inTypeExpr;
    for (;;)
    {
        Token token;
        if (parser->LookAheadToken(TokenType::LBracket))
        {
            IndexExpr* arrType = parser->astBuilder->create<IndexExpr>();
            arrType->loc = typeExpr->loc;
            arrType->baseExpression = typeExpr;
            parser->ReadToken(TokenType::LBracket);
            ScopedGenericDepthReset genericDepthScope(parser);
            if (!parser->LookAheadToken(TokenType::RBracket))
            {
                arrType->indexExprs.add(parser->ParseExpression());
            }
            parser->ReadToken(TokenType::RBracket);
            typeExpr = arrType;
        }
        else
            break;
    }
    return typeExpr;
}

// Parse array and pointer suffixes on a type expression.
static Expr* parsePostfixTypeSuffix(Parser* parser, Expr* inTypeExpr)
{
    auto typeExpr = inTypeExpr;
    for (;;)
    {
        Token token;
        if (parser->LookAheadToken(TokenType::LBracket))
        {
            IndexExpr* arrType = parser->astBuilder->create<IndexExpr>();
            arrType->loc = typeExpr->loc;
            arrType->baseExpression = typeExpr;
            parser->ReadToken(TokenType::LBracket);
            ScopedGenericDepthReset genericDepthScope(parser);
            if (!parser->LookAheadToken(TokenType::RBracket))
            {
                arrType->indexExprs.add(parser->ParseExpression());
            }
            parser->ReadToken(TokenType::RBracket);
            typeExpr = arrType;
        }
        else if (AdvanceIf(parser, TokenType::OpMul, &token))
        {
            PointerTypeExpr* ptrType = parser->astBuilder->create<PointerTypeExpr>();
            ptrType->loc = token.getLoc();
            ptrType->base.exp = typeExpr;
            typeExpr = ptrType;
        }
        else
            break;
    }
    return typeExpr;
}
/// Parse an expression of the form __fwd_diff(fn) where fn is an
/// identifier pointing to a function.
static Expr* parseForwardDifferentiate(Parser* parser)
{
    ForwardDifferentiateExpr* jvpExpr = parser->astBuilder->create<ForwardDifferentiateExpr>();

    parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    jvpExpr->baseFunction = parser->ParseExpression();

    parser->ReadToken(TokenType::RParent);

    return jvpExpr;
}

static NodeBase* parseForwardDifferentiate(Parser* parser, void* /* unused */)
{
    return parseForwardDifferentiate(parser);
}

/// Parse an expression of the form bwd_diff(fn) where fn is an
/// identifier pointing to a function.
static Expr* parseBackwardDifferentiate(Parser* parser)
{
    BackwardDifferentiateExpr* bwdDiffExpr =
        parser->astBuilder->create<BackwardDifferentiateExpr>();

    parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    bwdDiffExpr->baseFunction = parser->ParseExpression();

    parser->ReadToken(TokenType::RParent);

    return bwdDiffExpr;
}

static NodeBase* parseBackwardDifferentiate(Parser* parser, void* /* unused */)
{
    return parseBackwardDifferentiate(parser);
}

/// Parse an expression of the form __apply(fn) where fn is an
/// identifier pointing to a function.
static Expr* parseApplyForBwd(Parser* parser)
{
    ApplyForBwdExpr* applyExpr = parser->astBuilder->create<ApplyForBwdExpr>();

    parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    applyExpr->baseFunction = parser->ParseExpression();

    parser->ReadToken(TokenType::RParent);

    return applyExpr;
}

static NodeBase* parseApplyForBwd(Parser* parser, void* /* unused */)
{
    return parseApplyForBwd(parser);
}

static Expr* parseFuncAsTypeExpr(Parser* parser)
{
    // Parse an expr of the form `__func_as_type(fn)`
    FuncAsTypeExpr* funcAsTypeExpr = parser->astBuilder->create<FuncAsTypeExpr>();
    parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);
    funcAsTypeExpr->base = parser->ParseExpression();
    parser->ReadToken(TokenType::RParent);

    return funcAsTypeExpr;
}

// parseFuncAsTypeExpr
static NodeBase* parseFuncAsTypeExpr(Parser* parser, void* /* unused */)
{
    return parseFuncAsTypeExpr(parser);
}

static Expr* parseDispatchKernel(Parser* parser)
{
    DispatchKernelExpr* dispatchExpr = parser->astBuilder->create<DispatchKernelExpr>();

    parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    dispatchExpr->baseFunction = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    dispatchExpr->dispatchSize = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    dispatchExpr->threadGroupSize = parser->ParseArgExpr();
    parser->ReadToken(TokenType::RParent);

    return dispatchExpr;
}

static Expr* parseDispatch(Parser* parser)
{
    DispatchKernelExpr* dispatchExpr = parser->astBuilder->create<DispatchKernelExpr>();

    parser->ReadToken(TokenType::LParent);

    dispatchExpr->baseFunction = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    dispatchExpr->dispatchSize = parser->ParseArgExpr();
    parser->ReadToken(TokenType::RParent);

    return dispatchExpr;
}

/// Parses `__lambda_type("module", identity)<args>...`, the reflection-name form that refers to
/// a lambda type by declaration identity. Each `<...>` group belongs to one enclosing generic of
/// the lambda, outermost first; see `LambdaTypeExpr`.
static Expr* parseLambdaType(Parser* parser)
{
    auto expr = parser->astBuilder->create<LambdaTypeExpr>();
    expr->scope = parser->currentScope;

    parser->ReadToken(TokenType::LParent);
    expr->moduleName =
        getStringLiteralTokenValue(parser->ReadToken(TokenType::StringLiteral), parser->sink);
    parser->ReadToken(TokenType::Comma);
    expr->identity = parser->ReadToken(TokenType::Identifier).getLogicalSpelling();
    parser->ReadToken(TokenType::RParent);

    while (parser->LookAheadToken(TokenType::OpLess))
    {
        auto group = parser->astBuilder->create<GenericAppExpr>();
        group->loc = parser->tokenReader.peekLoc();
        parseGenericAppArgs(parser, group);
        expr->genericArgGroups.add(group);
    }
    return expr;
}

static Expr* parseMakeGraphicsPipeline(Parser* parser)
{
    MakeGraphicsPipelineExpr* pipelineExpr = parser->astBuilder->create<MakeGraphicsPipelineExpr>();

    parser->ReadToken(TokenType::LParent);

    pipelineExpr->baseFunction = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    pipelineExpr->fragmentFunction = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    pipelineExpr->settings = parser->ParseArgExpr();
    parser->ReadToken(TokenType::RParent);

    return pipelineExpr;
}

static NodeBase* parseDispatchKernel(Parser* parser, void* /* unused */)
{
    return parseDispatchKernel(parser);
}

static NodeBase* parseDispatch(Parser* parser, void* /* unused */)
{
    return parseDispatch(parser);
}

static NodeBase* parseMakeGraphicsPipeline(Parser* parser, void* /* unused */)
{
    return parseMakeGraphicsPipeline(parser);
}

static NodeBase* parseLambdaType(Parser* parser, void* /* unused */)
{
    return parseLambdaType(parser);
}

static Expr* parseRayPipelineCall(Parser* parser, RayPipelineCallExpr::Kind kind)
{
    auto expr = parser->astBuilder->create<RayPipelineCallExpr>();
    expr->kind = kind;
    parser->ReadToken(TokenType::LParent);
    if (kind != RayPipelineCallExpr::Kind::Dispatch)
    {
        expr->pipeline = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
        if (kind == RayPipelineCallExpr::Kind::Hit || kind == RayPipelineCallExpr::Kind::HitGroup)
        {
            expr->geometrySlot = parser->ParseArgExpr();
            parser->ReadToken(TokenType::Comma);
        }
        expr->raySlot = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
    }
    if (kind == RayPipelineCallExpr::Kind::HitGroup)
    {
        expr->payloadTypeExpr.exp = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
        expr->attributeTypeExpr.exp = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
    }
    expr->baseFunction = parser->ParseArgExpr();
    if (kind == RayPipelineCallExpr::Kind::HitGroup)
    {
        parser->ReadToken(TokenType::Comma);
        expr->anyHitFunction = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
        expr->intersectionFunction = parser->ParseArgExpr();
    }
    if (kind == RayPipelineCallExpr::Kind::Dispatch)
    {
        parser->ReadToken(TokenType::Comma);
        expr->extent = parser->ParseArgExpr();
        parser->ReadToken(TokenType::Comma);
        expr->maxRecursion = parser->ParseArgExpr();
    }
    parser->ReadToken(TokenType::RParent);
    return expr;
}

static NodeBase* parseSetRayMiss(Parser* parser, void*)
{
    return parseRayPipelineCall(parser, RayPipelineCallExpr::Kind::Miss);
}

static NodeBase* parseSetRayHitShader(Parser* parser, void*)
{
    return parseRayPipelineCall(parser, RayPipelineCallExpr::Kind::Hit);
}

static NodeBase* parseSetRayHitGroup(Parser* parser, void*)
{
    return parseRayPipelineCall(parser, RayPipelineCallExpr::Kind::HitGroup);
}

static NodeBase* parseDispatchRays(Parser* parser, void*)
{
    return parseRayPipelineCall(parser, RayPipelineCallExpr::Kind::Dispatch);
}

// (a,b,c) style tuples, curently unused
#if 0
    static Expr* parseTupleTypeExpr(Parser* parser)
    {
        parser->ReadToken(TokenType::LParent);
        TupleTypeExpr* expr = parser->astBuilder->create<TupleTypeExpr>();
        while(!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
        {
            expr->members.add(parser->ParseTypeExp());
            if(AdvanceIf(parser, TokenType::RParent))
                break;
            parser->ReadToken(TokenType::Comma);
        }
        return expr;
    }
#endif

static Expr* parseFuncTypeExpr(Parser* parser)
{
    parser->ReadToken(TokenType::LParent);
    auto expr = parser->astBuilder->create<FuncTypeExpr>();
    while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
    {
        expr->parameters.add(parser->ParseTypeExp());
        if (AdvanceIf(parser, TokenType::RParent))
            break;
        parser->ReadToken(TokenType::Comma);
    }
    parser->ReadToken(TokenType::RightArrow);
    expr->result = parser->ParseTypeExp();
    return expr;
}

/// Apply the given `modifiers` (if any) to the given `typeExpr`
static Expr* _applyModifiersToTypeExpr(Parser* parser, Expr* typeExpr, Modifiers const& modifiers)
{
    if (modifiers.first)
    {
        // Currently, we represent a type with modifiers applied to it as
        // an AST node of the `ModifiedTypeExpr` class. We will create
        // one here and make it be the home for our `typeModifiers`.
        //
        ModifiedTypeExpr* modifiedTypeExpr = parser->astBuilder->create<ModifiedTypeExpr>();
        modifiedTypeExpr->base.exp = typeExpr;
        modifiedTypeExpr->modifiers = modifiers;
        return modifiedTypeExpr;
    }
    else
    {
        // If none of the modifiers were type modifiers, we can leave
        // the existing type expression alone.
        return typeExpr;
    }
}

/// Move any type modifier in `ioBaseModifiers` to the given `typeExpr`.
///
/// If any type modifiers were present, `ioBaseModifiers` will be updated
/// to only include those modifiers that were not type modifiers (if any).
///
/// If no type modifiers were present, `ioBaseModifiers` will remain unchanged.
///
static Expr* _moveTypeModifiersToTypeExpr(
    Parser* parser,
    Expr* typeExpr,
    Modifiers& ioBaseModifiers)
{
    // The `Modifiers` that were passed in as `ioBaseModifiers` comprise
    // a singly-linked list of `Modifier` nodes.
    //
    // It is possible that some of these modifiers represent type modifiers and,
    // if so, we want to transfer those modifiers to apply to the type given
    // by `typeExpr`. Any remaining modifiers that are not type modifiers will
    // be left in the `ioBaseModifiers` list.
    //
    // The type modifiers will be collected into their own `Modifiers` list,
    // and we will retain a poiner to the final pointer in the linked list
    // (the one that is null), so that we can append to the end.
    //
    Modifiers typeModifiers;
    Modifier** typeModifierLink = &typeModifiers.first;

    // While iterating over the base modifiers, we need to be able to remove
    // a linked-list node while inspecting it, so we will similarly keep a "link"
    // variable that points at whatever location points to the current node
    // (either the head of the list, or the `next` pointer in the previous modifier)
    //
    Modifier** baseModifierLink = &ioBaseModifiers.first;
    while (auto baseModifier = *baseModifierLink)
    {
        // We want to detect whether we have a type modifier or not.
        //
        auto typeModifier = as<TypeModifier>(baseModifier);

        // The easy case is when we *don't* have a type modifier.
        //
        if (!typeModifier)
        {
            // We want to leave the modifier where it is (in the list
            // of "base" modifiers), and advance to the next one in order.
            //
            baseModifierLink = &baseModifier->next;
        }
        else
        {
            // If we have a type modifier, we need to graft it onto
            // the list of type modifiers. This is done by writing
            // a pointer to the type modifier into the "link" for
            // the type modifier list, and updating the link to point
            // to the `next` field of the current modifier (since that
            // will be the location any further type modifiers need
            // to be linked).
            //
            *typeModifierLink = typeModifier;
            typeModifierLink = &typeModifier->next;

            // The above logic puts `typeModifier` into the type modifer
            // list, but it doesn't remove it from the base modifier list.
            // In order to do that we must replace the pointer to `typeModifer`
            // with a pointer to whatever is next in the base list, and also
            // null out the `next` field of `typeModifier` so that it no
            // longer points to the base modifiers that come after it.
            //
            *baseModifierLink = typeModifier->next;
            typeModifier->next = nullptr;

            // Note: We do *not* need to update `baseModifierLink` before
            // the next loop iteration, because `*baseModifierLink` has
            // already been updated so that it points to the next node
            // we want to visit.
        }
    }

    // If we ended up finding any type modifiers, we want to apply them
    // to the type expression.
    //
    return _applyModifiersToTypeExpr(parser, typeExpr, typeModifiers);
}

static TypeSpec _applyModifiersToTypeSpec(Parser* parser, TypeSpec typeSpec, Modifiers& modifiers)
{
    // It is possible that the form of the type specifier will have
    // included a declaration directly (e.g., using `struct { ... }`
    // as a type specifier to declare both a type and value(s) of that
    // type in one go).
    //
    if (auto decl = typeSpec.decl)
    {
        // In the case where there *is* a declaration, we want to apply
        // any modifiers that logically belong to the type to the type,
        // and any modifiers that logically belong to the declaration to
        // the declaration.
        //
        typeSpec.expr = _moveTypeModifiersToTypeExpr(parser, typeSpec.expr, modifiers);

        // Any remaining modifiers should instead be applied to the declaration.
        _addModifiers(decl, modifiers);
    }
    else
    {
        // If there are modifiers, then we apply *all* of them to the type expression.
        // This may result in modifiers being applied that do not belong on a type;
        // in that case we rely on downstream semantic checking to diagnose any error.
        //
        typeSpec.expr = _applyModifiersToTypeExpr(parser, typeSpec.expr, modifiers);
    }

    return typeSpec;
}

/// Reports whether the next token starts a traditional integer type specifier in HLSL input.
static bool isHLSLTraditionalIntegerTypeSpecifierStart(Parser* parser)
{
    return parser->getSourceLanguage() == SourceLanguage::HLSL &&
           (parser->LookAheadToken("unsigned") || parser->LookAheadToken("signed"));
}

/// Parses an HLSL integer type specifier that starts with `unsigned` or `signed`.
///
/// Consider these examples:
///
///     unsigned int value;
///     vector<unsigned int, 4> values;
///
/// The first example reaches this routine through `_parseSimpleTypeSpec`, where the parser already
/// knows it needs a type. The second reaches it through `parseAtomicExpr`, because a generic
/// argument can be either a type or a value. Keeping the grammar here gives both paths the same
/// recognition and diagnostic recovery rules.
/// Returns `HLSLUnsignedTypeExpr` for an accepted spelling and a non-null `IncompleteExpr` after
/// diagnosing a rejected spelling.
static Expr* parseHLSLTraditionalIntegerTypeSpecifier(Parser* parser)
{
    SLANG_ASSERT(isHLSLTraditionalIntegerTypeSpecifierStart(parser));

    const Token signToken = parser->ReadToken(TokenType::Identifier);
    const bool isUnsigned = signToken.getLogicalSpelling() == "unsigned";

    StringBuilder typeNameBuilder;
    typeNameBuilder << signToken.getLogicalSpelling();

    bool hasUnsupportedTypeNameSuffix = false;
    if (AdvanceIf(parser, "int"))
    {
        typeNameBuilder << " int";
    }
    else if (
        parser->LookAheadToken("char") || parser->LookAheadToken("short") ||
        parser->LookAheadToken("long"))
    {
        const Token widthToken = parser->ReadToken(TokenType::Identifier);
        typeNameBuilder << " " << widthToken.getLogicalSpelling();
        hasUnsupportedTypeNameSuffix = true;

        if (widthToken.getLogicalSpelling() == "long" && AdvanceIf(parser, "long"))
            typeNameBuilder << " long";

        // C and C++ also allow a trailing `int` in spellings such as `unsigned short int`.
        // Consume it as part of the unsupported spelling so it does not produce an unrelated
        // follow-on error.
        if (widthToken.getLogicalSpelling() != "char" && AdvanceIf(parser, "int"))
            typeNameBuilder << " int";
    }

    // Diagnose the complete spelling first, because suggesting `int` for a type such as
    // `signed short` would discard the requested width.
    if (hasUnsupportedTypeNameSuffix)
    {
        parser->sink->diagnose(Diagnostics::UnsupportedTraditionalIntegerTypeNameInHlsl{
            .typeName = typeNameBuilder.produceString(),
            .location = signToken.getLoc()});
    }
    else if (!isUnsigned)
    {
        parser->sink->diagnose(Diagnostics::SignedTypeNameInHlsl{.location = signToken.getLoc()});
    }
    else
    {
        auto expr = parser->astBuilder->create<HLSLUnsignedTypeExpr>();
        expr->loc = signToken.getLoc();
        return expr;
    }

    auto errorExpr = parser->astBuilder->create<IncompleteExpr>();
    errorExpr->loc = signToken.getLoc();
    return errorExpr;
}

/// Parse a type specifier, without dealing with modifiers.
static TypeSpec _parseSimpleTypeSpec(Parser* parser)
{
    TypeSpec typeSpec;
    Expr* typeExpr = nullptr;

    // We may see a `struct` (or `enum` or `class`) tag specified here, and need to act
    // accordingly
    //
    // TODO(tfoley): Handle the case where the user is just using `struct`
    // as a way to name an existing struct "tag" (e.g., `struct Foo foo;`)
    //
    // TODO: We should really make these keywords be registered like any other
    // syntax category, rather than be special-cased here. The main issue here
    // is that we need to allow them to be used as type specifiers, as in:
    //
    //      struct Foo { int x } foo;
    //
    // The ideal answer would be to register certain keywords as being able
    // to parse a type specifier, and look for those keywords here.
    // We should ideally add special case logic that bails out of declarator
    // parsing iff we have one of these kinds of type specifiers and the
    // closing `}` is at the end of its line, as a bit of a special case
    // to allow the common idiom.
    //
    if (isHLSLTraditionalIntegerTypeSpecifierStart(parser))
    {
        typeExpr = parseHLSLTraditionalIntegerTypeSpecifier(parser);
    }
    else if (parser->LookAheadToken("struct"))
    {
        auto decl = parser->ParseStruct();
        typeSpec.decl = decl;
        typeSpec.expr = createDeclRefType(parser, decl);
        return typeSpec;
    }
    else if (parser->LookAheadToken("class"))
    {
        // HLSL `class` declarations have value semantics and use the struct grammar.
        // Slang `class` declarations use the reference-type `ClassDecl` representation.
        Decl* decl;
        if (parser->getSourceLanguage() == SourceLanguage::HLSL)
            decl = parser->ParseStruct(parser->astBuilder->create<HLSLClassDecl>());
        else
            decl = parser->ParseClass();
        typeSpec.decl = decl;
        typeSpec.expr = createDeclRefType(parser, decl);
        return typeSpec;
    }
    else if (parser->LookAheadToken("enum"))
    {
        auto decl = parseEnumDecl(parser);
        typeSpec.decl = decl;
        typeSpec.expr = createDeclRefType(parser, decl);
        return typeSpec;
    }
    else if (
        parser->LookAheadToken("expand") || parser->LookAheadToken("each") ||
        parser->LookAheadToken("__first") || parser->LookAheadToken("__last") ||
        parser->LookAheadToken("__trimFirst") || parser->LookAheadToken("__trimLast") ||
        parser->LookAheadToken("__shapeConcat") || parser->LookAheadToken("__shapePermute") ||
        parser->LookAheadToken("__shapeSwap") || parser->LookAheadToken("__shapeReduce") ||
        parser->LookAheadToken("__packBranch"))
    {
        typeExpr = parsePrefixExpr(parser);
    }
    // Uncomment should we decide to enable (a,b,c) tuple types
    // else if(parser->LookAheadToken(TokenType::LParent))
    // {
    //     typeSpec.expr = parseTupleTypeExpr(parser);
    //     return typeSpec;
    // }
    else if (AdvanceIf(parser, "functype"))
    {
        typeSpec.expr = parseFuncTypeExpr(parser);
        return typeSpec;
    }
    else if (AdvanceIf(parser, "__func_as_type"))
    {
        typeSpec.expr = parseFuncAsTypeExpr(parser);
        return typeSpec;
    }
    else
    {
        bool inGlobalScope = false;
        if (AdvanceIf(parser, TokenType::Scope))
        {
            inGlobalScope = true;
        }

        Token typeName = parser->ReadToken(TokenType::Identifier);

        auto basicType = parser->astBuilder->create<VarExpr>();
        if (inGlobalScope)
            basicType->scope = parser->currentModule->ownedScope;
        else
            basicType->scope = parser->currentLookupScope;
        basicType->loc = typeName.getLoc();
        basicType->name = typeName.getNameOrNull();

        typeExpr = basicType;
    }

    bool shouldLoop = true;
    while (shouldLoop)
    {
        switch (peekTokenType(parser))
        {
        case TokenType::OpLess:
            typeExpr = parseGenericApp(parser, typeExpr);
            break;
        case TokenType::Scope:
            {
                auto opToken = parser->ReadToken(TokenType::Scope);
                typeExpr = parseStaticMemberType(parser, typeExpr, opToken.getLoc());
                break;
            }
        case TokenType::Dot:
            {
                auto opToken = parser->ReadToken(TokenType::Dot);
                typeExpr = parseMemberType(parser, typeExpr, opToken.getLoc());
                break;
            }
        default:
            shouldLoop = false;
        }
    }

    typeSpec.expr = typeExpr;
    return typeSpec;
}

static Modifier* findPotentialGLSLInterfaceBlockModifier(Parser* parser, Modifiers& mods)
{
    if (parser->getSourceLanguage() != SourceLanguage::GLSL)
        return nullptr;

    for (auto mod : mods)
    {
        if (as<HLSLUniformModifier>(mod) || as<InModifier>(mod) || as<OutModifier>(mod))
            return mod;
    }
    return nullptr;
}

/// Parse a type specifier, following the given list of modifiers.
///
/// If there are any modifiers in `ioModifiers`, this function may modify it
/// by stripping out any type modifiers and attaching them to the `TypeSpec`.
/// Any modifiers that are not type modifiers will be left where they were.
///
static TypeSpec _parseTypeSpec(Parser* parser, Modifiers& ioModifiers)
{
    TypeSpec typeSpec = _parseSimpleTypeSpec(parser);

    // We don't know whether `ioModifiers` has any modifiers in it,
    // or which of them might be type modifiers, so we will delegate
    // figuring that out to a subroutine.
    //
    typeSpec.expr = _moveTypeModifiersToTypeExpr(parser, typeSpec.expr, ioModifiers);

    return typeSpec;
}

/// Parse a type specifier, including any leading modifiers.
///
/// Note that all the modifiers that precede the type specifier
/// will end up as modifiers for the type specifier even if they
/// should *not* be allowed as modifiers on a type.
///
/// This function should not be used in contexts where a type specifier
/// is being parsed as part of a declaration, such that a subset of
/// the modifiers might inhere to the declaration rather than the
/// type specifier.
///
static TypeSpec _parseTypeSpec(Parser* parser)
{
    Modifiers modifiers = ParseModifiers(parser);
    TypeSpec typeSpec = _parseSimpleTypeSpec(parser);

    typeSpec = _applyModifiersToTypeSpec(parser, typeSpec, modifiers);

    return typeSpec;
}

/// Parse a declarator-based declaration, such as `int a = 1, b = a < 2;`.
///
/// A single declaration is returned without being completed, and the caller
/// completes it with `CompleteDecl`. A `DeclGroup` is returned with all of its
/// members already completed, and must not be completed again.
static DeclBase* ParseDeclaratorDecl(
    Parser* parser,
    ContainerDecl* containerDecl,
    Modifiers& modifiers)
{
    SourceLoc startPosition = parser->tokenReader.peekLoc();

    auto typeSpec = _parseTypeSpec(parser, modifiers);

    if (typeSpec.expr == nullptr && typeSpec.decl == nullptr)
    {
        return nullptr;
    }


    // We may need to build up multiple declarations in a group,
    // but the common case will be when we have just a single
    // declaration
    DeclGroupBuilder declGroupBuilder(parser, containerDecl, modifiers, startPosition);

    // The type specifier may include a declaration. E.g.,
    // it might declare a `struct` type.
    if (typeSpec.decl)
        declGroupBuilder.addDecl(typeSpec.decl);
    else
    {
        // Allow using brackets directly after type name to declare an array typed variable.
        typeSpec.expr = parseBracketTypeSuffix(parser, typeSpec.expr);
    }

    if (AdvanceIf(parser, TokenType::Semicolon))
    {
        // No actual variable is being declared here, but
        // that might not be an error.

        auto result = declGroupBuilder.getResult();
        if (!result)
        {
            parser->sink->diagnose(
                Diagnostics::DeclarationDidntDeclareAnything{.location = startPosition});
        }
        return result;
    }

    // It is possible that we have a plain `struct`, `enum`,
    // or similar declaration that isn't being used to declare
    // any variable, and the user didn't put a trailing
    // semicolon on it:
    //
    //      struct Batman
    //      {
    //          int cape;
    //      }
    //
    // We want to allow this syntax (rather than give an
    // inscrutable error), but also support the less common
    // idiom where that declaration is used as part of
    // a variable declaration:
    //
    //      struct Robin
    //      {
    //          float tights;
    //      } boyWonder;
    //
    // As a bit of a hack (insofar as it means we aren't
    // *really* compatible with arbitrary HLSL code), we
    // will check if there are any more tokens on the
    // same line as the closing `}`, and if not, we
    // will treat it like the end of the declaration.
    //
    // Just as a safety net, only apply this logic for
    // a file that is being passed in as "true" Slang code.
    //
    if (parser->getSourceLanguage() == SourceLanguage::Slang)
    {
        if (typeSpec.decl)
        {
            if (peekToken(parser).getTypeTag() == TokenType::EndOfFile ||
                (peekToken(parser).getFlags() & TokenFlag::AtStartOfLine))
            {
                // The token after the `}` is at the start of its
                // own line, which means it can't be on the same line.
                //
                // This means the programmer probably wants to
                // just treat this as a declaration.
                return declGroupBuilder.getResult();
            }
        }
    }


    // A type declared by the type specifier is visible to the initializer of
    // the first declarator, as in `struct S { ... } s = { S::N < 2 };`.
    if (typeSpec.decl)
        declGroupBuilder.beginGroup();

    InitDeclarator initDeclarator = parseInitDeclarator(parser, kDeclaratorParseOptions_None);

    DeclaratorInfo declaratorInfo;
    declaratorInfo.typeSpec = typeSpec.expr;


    // Rather than parse function declarators properly for now,
    // we'll just do a quick disambiguation here. This won't
    // matter unless we actually decide to support function-type parameters,
    // using C syntax.
    //
    if ((parser->tokenReader.peekTokenType() == TokenType::LParent ||
         parser->tokenReader.peekTokenType() == TokenType::OpLess)

        // Only parse as a function if we didn't already see mutually-exclusive
        // constructs when parsing the declarator.
        && !initDeclarator.initializer && !initDeclarator.semantics.first)
    {
        // This declarator is followed by a parameter list (or generic `<`), so it declares a
        // function -- the one context where an `operator <op>` name is legal.
        UnwrapDeclarator(parser, initDeclarator, &declaratorInfo, /*allowOperatorName*/ true);

        // diagnose new type declaration, which is not allowed in function
        // return type expression. The type was already completed above, so it
        // stays a member of the container and later uses of it still resolve.
        if (typeSpec.decl)
        {
            StringBuilder sb;
            printDiagnosticArg(sb, typeSpec.decl->astNodeType);
            parser->sink->diagnose(Diagnostics::DeclNotAllowed{
                .declType = sb.produceString(),
                .location = typeSpec.decl->loc});
        }

        return parseTraditionalFuncDecl(parser, declaratorInfo);
    }

    // Otherwise we are looking at a variable declaration, which could be one in a sequence...

    if (AdvanceIf(parser, TokenType::Semicolon))
    {
        // easy case: we only had a single declaration!
        UnwrapDeclarator(parser, initDeclarator, &declaratorInfo);
        VarDeclBase* firstDecl = CreateVarDeclForContext(parser->astBuilder, containerDecl);
        CompleteVarDecl(parser, firstDecl, declaratorInfo);

        declGroupBuilder.addDecl(firstDecl);
        return declGroupBuilder.getResult();
    }

    // Otherwise we have multiple declarations in a sequence, and these
    // declarations need to somehow share both the type spec and modifiers.
    //
    // If there are any errors in the type specifier, we only want to hear
    // about it once, so we need to share structure rather than just
    // clone syntax.

    auto sharedTypeSpec = parser->astBuilder->create<SharedTypeExpr>();
    sharedTypeSpec->loc = typeSpec.expr->loc;
    sharedTypeSpec->base = TypeExp(typeSpec.expr);

    for (;;)
    {
        declaratorInfo.typeSpec = sharedTypeSpec;
        UnwrapDeclarator(parser, initDeclarator, &declaratorInfo);

        VarDeclBase* varDecl = CreateVarDeclForContext(parser->astBuilder, containerDecl);
        CompleteVarDecl(parser, varDecl, declaratorInfo);

        declGroupBuilder.addDecl(varDecl);

        // end of the sequence?
        if (AdvanceIf(parser, TokenType::Semicolon))
            return declGroupBuilder.getResult();

        // ad-hoc recovery, to avoid infinite loops
        if (parser->isRecovering)
        {
            parser->ReadToken(TokenType::Semicolon);
            return declGroupBuilder.getResult();
        }

        // Let's default to assuming that a missing `,`
        // indicates the end of a declaration,
        // where a `;` would be expected, and not
        // a continuation of this declaration, where
        // a `,` would be expected (this is tailoring
        // the diagnostic message a bit).
        //
        // TODO: a more advanced heuristic here might
        // look at whether the next token is on the
        // same line, to predict whether `,` or `;`
        // would be more likely...

        if (!AdvanceIf(parser, TokenType::Comma))
        {
            parser->ReadToken(TokenType::Semicolon);
            // We don't need to enter recovering mode if next token isn't semicolon.
            // In this case we just continue parsing the token as the next decl.
            parser->isRecovering = false;
            return declGroupBuilder.getResult();
        }

        // expect another variable declaration...
        //
        // The declarator just parsed is visible to the initializer of the
        // next one. After the first `,` the group exists, and `addDecl` has
        // already completed each declarator, so only the first call here
        // completes anything.
        declGroupBuilder.beginGroup();
        initDeclarator = parseInitDeclarator(parser, kDeclaratorParseOptions_None);
    }
}

/// Parse the "register name" part of a `register` or `packoffset` semantic.
///
/// The syntax matched is:
///
///     register-name-and-component-mask ::= register-name component-mask?
///     register-name ::= identifier
///     component-mask ::= '.' identifier
///
static void parseHLSLRegisterNameAndOptionalComponentMask(
    Parser* parser,
    HLSLLayoutSemantic* semantic)
{
    semantic->registerName = parser->ReadToken(TokenType::Identifier);
    if (AdvanceIf(parser, TokenType::Dot))
    {
        semantic->componentMask = parser->ReadToken(TokenType::Identifier);
    }
}

/// Parse an HLSL `register` semantic.
///
/// The syntax matched is:
///
///     register-semantic ::= 'register' '(' register-name-and-component-mask register-space?
///     ')' register-space ::= ',' identifier
///
static void parseHLSLRegisterSemantic(Parser* parser, HLSLRegisterSemantic* semantic)
{
    // Read the `register` keyword
    semantic->name = parser->ReadToken(TokenType::Identifier);

    // Expect a parenthized list of additional arguments
    parser->ReadToken(TokenType::LParent);

    // First argument is a required register name and optional component mask
    parseHLSLRegisterNameAndOptionalComponentMask(parser, semantic);

    // Second argument is an optional register space
    if (AdvanceIf(parser, TokenType::Comma))
    {
        semantic->spaceName = parser->ReadToken(TokenType::Identifier);
    }

    parser->ReadToken(TokenType::RParent);
}

/// Parse an HLSL `packoffset` semantic.
///
/// The syntax matched is:
///
///     packoffset-semantic ::= 'packoffset' '(' register-name-and-component-mask ')'
///
static void parseHLSLPackOffsetSemantic(Parser* parser, HLSLPackOffsetSemantic* semantic)
{
    // Read the `packoffset` keyword
    semantic->name = parser->ReadToken(TokenType::Identifier);

    // Expect a parenthized list of additional arguments
    parser->ReadToken(TokenType::LParent);

    // First and only argument is a required register name and optional component mask
    parseHLSLRegisterNameAndOptionalComponentMask(parser, semantic);

    parser->ReadToken(TokenType::RParent);
}

static RayPayloadAccessSemantic* _parseRayPayloadAccessSemantic(
    Parser* parser,
    RayPayloadAccessSemantic* semantic)
{
    parser->FillPosition(semantic);

    // Read the keyword that introduced the semantic
    semantic->name = parser->ReadToken(TokenType::Identifier);

    parser->ReadToken(TokenType::LParent);

    for (;;)
    {
        if (AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
            break;

        auto stageName = parser->ReadToken(TokenType::Identifier);
        semantic->stageNameTokens.add(stageName);

        if (AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
            break;

        expect(parser, TokenType::Comma);
    }

    return semantic;
}

template<typename T>
static T* _parseRayPayloadAccessSemantic(Parser* parser)
{
    T* semantic = parser->astBuilder->create<T>();
    _parseRayPayloadAccessSemantic(parser, semantic);
    return semantic;
}

//
// semantic ::= identifier ( '(' args ')' )?
//
static Modifier* ParseSemantic(Parser* parser)
{
    if (parser->LookAheadToken("register"))
    {
        HLSLRegisterSemantic* semantic = parser->astBuilder->create<HLSLRegisterSemantic>();
        parser->FillPosition(semantic);
        parseHLSLRegisterSemantic(parser, semantic);
        return semantic;
    }
    else if (parser->LookAheadToken("packoffset"))
    {
        HLSLPackOffsetSemantic* semantic = parser->astBuilder->create<HLSLPackOffsetSemantic>();
        parser->FillPosition(semantic);
        parseHLSLPackOffsetSemantic(parser, semantic);
        return semantic;
    }
    else if (parser->LookAheadToken("read") && parser->LookAheadToken(TokenType::LParent, 1))
    {
        return _parseRayPayloadAccessSemantic<RayPayloadReadSemantic>(parser);
    }
    else if (parser->LookAheadToken("write") && parser->LookAheadToken(TokenType::LParent, 1))
    {
        return _parseRayPayloadAccessSemantic<RayPayloadWriteSemantic>(parser);
    }
    else if (parser->LookAheadToken(TokenType::Identifier))
    {
        HLSLSimpleSemantic* semantic = parser->astBuilder->create<HLSLSimpleSemantic>();
        parser->FillPosition(semantic);
        semantic->name = parser->ReadToken(TokenType::Identifier);
        return semantic;
    }
    else if (parser->LookAheadToken(TokenType::IntegerLiteral))
    {
        BitFieldModifier* bitWidthMod = parser->astBuilder->create<BitFieldModifier>();
        parser->FillPosition(bitWidthMod);
        const auto token = parser->tokenReader.advanceToken();
        bitWidthMod->width = getIntegerLiteralValue(token, parser->sink);
        return bitWidthMod;
    }
    else if (parser->LookAheadToken(TokenType::CompletionRequest))
    {
        HLSLSimpleSemantic* semantic = parser->astBuilder->create<HLSLSimpleSemantic>();
        parser->FillPosition(semantic);
        semantic->name = parser->ReadToken();
        return semantic;
    }
    else
    {
        // expect an identifier, just to produce an error message
        parser->ReadToken(TokenType::Identifier);
        return nullptr;
    }
}

//
// opt-semantics ::= (':' semantic)*
//
static Modifiers _parseOptSemantics(Parser* parser)
{
    Modifiers modifiers;

    if (!AdvanceIf(parser, TokenType::Colon))
        return modifiers;

    Modifier** link = &modifiers.first;
    SLANG_ASSERT(!*link);

    for (;;)
    {
        Modifier* semantic = ParseSemantic(parser);
        if (semantic)
        {
            *link = semantic;
            link = &semantic->next;
        }

        // If we see a '<', ignore the remaining.
        if (AdvanceIf(parser, TokenType::OpLess))
        {
            for (;;)
            {
                auto token = parser->tokenReader.peekToken();
                if (token.getTypeTag() == TokenType::EndOfFile)
                    break;
                else if (token.getTypeTag() == TokenType::OpGreater)
                    break;
                else
                    parser->tokenReader.advanceToken();
            }
            parser->ReadToken(TokenType::OpGreater);
        }

        // If we see another `:`, then that means there
        // is yet another semantic to be processed.
        // Otherwise we assume we are at the end of the list.
        //
        // TODO: This could produce sub-optimal diagnostics
        // when the user *meant* to apply multiple semantics
        // to a single declaration:
        //
        //     Foo foo : register(t0)   register(s0);
        //                            ^
        //         missing ':' here   |
        //
        // However, that is an uncommon occurence, and trying
        // to continue parsing semantics here even if we didn't
        // see a colon forces us to be careful about
        // avoiding an infinite loop here.
        if (!AdvanceIf(parser, TokenType::Colon))
        {
            return modifiers;
        }
    }
}


static void _parseOptSemantics(Parser* parser, Decl* decl)
{
    _addModifiers(decl, _parseOptSemantics(parser));
}

static Decl* ParseBufferBlockDecl(
    Parser* parser,
    String bufferWrapperTypeName,
    String* additionalTypeArg = nullptr)
{
    // An HLSL declaration of a constant buffer like this:
    //
    //     cbuffer Foo : register(b0) { int a; float b; };
    //
    // is treated as syntax sugar for a type declaration
    // and then a global variable declaration using that type:
    //
    //     struct $anonymous { int a; float b; };
    //     ConstantBuffer<$anonymous> Foo;
    //
    // where `$anonymous` is a fresh name, and the variable
    // declaration is made to be "transparent" so that lookup
    // will see through it to the members inside.

    auto bufferWrapperTypeNamePos = parser->tokenReader.peekLoc();

    // We are going to represent each buffer as a pair of declarations.
    // The first is a type declaration that holds all the members, while
    // the second is a variable declaration that uses the buffer type.
    StructDecl* bufferDataTypeDecl = parser->astBuilder->create<StructDecl>();

    if (parser->pendingModifiers)
    {
        // Clone visibility modifier from cbuffer decl to the internal struct type decl.
        // For example, if cbuffer is public, we want the element buffer type to also be
        // public.
        if (auto visModifier = parser->pendingModifiers->findModifier<VisibilityModifier>())
        {
            auto cloneVisModifier =
                (VisibilityModifier*)parser->astBuilder->createByNodeType(visModifier->astNodeType);
            cloneVisModifier->keywordName = visModifier->keywordName;
            cloneVisModifier->loc = visModifier->loc;
            addModifier(bufferDataTypeDecl, cloneVisModifier);
        }
    }

    VarDecl* bufferVarDecl = parser->astBuilder->create<VarDecl>();

    // Both declarations will have a location that points to the name
    parser->FillPosition(bufferDataTypeDecl);
    parser->FillPosition(bufferVarDecl);

    auto reflectionNameToken = parser->ReadToken(TokenType::Identifier);

    // Attach the reflection name to the block so we can use it
    auto reflectionNameModifier = parser->astBuilder->create<ParameterGroupReflectionName>();
    reflectionNameModifier->nameAndLoc = NameLoc(reflectionNameToken);
    addModifier(bufferVarDecl, reflectionNameModifier);

    // The parameter group type need to have its name generated.
    bufferDataTypeDecl->nameAndLoc.name =
        generateName(parser, "ParameterGroup_" + String(reflectionNameToken.getLogicalSpelling()));


    // TODO(tfoley): We end up constructing unchecked syntax here that
    // is expected to type check into the right form, but it might be
    // cleaner to have a more explicit desugaring pass where we parse
    // these constructs directly into the AST and *then* desugar them.

    // Construct a type expression to reference the buffer data type
    auto bufferDataTypeExpr = parser->astBuilder->create<VarExpr>();
    bufferDataTypeExpr->loc = bufferDataTypeDecl->loc;
    bufferDataTypeExpr->name = bufferDataTypeDecl->nameAndLoc.name;
    bufferDataTypeExpr->scope = parser->currentScope;

    // Construct a type expression that represents the type for the variable,
    // which is the wrapper type applied to the data type
    if (bufferWrapperTypeName.getLength())
    {
        // Construct a type expression to reference the type constructor
        auto bufferWrapperTypeExpr = parser->astBuilder->create<VarExpr>();
        bufferWrapperTypeExpr->loc = bufferWrapperTypeNamePos;
        bufferWrapperTypeExpr->name = getName(parser, bufferWrapperTypeName);

        // Always need to look this up in the outer scope,
        // so that it won't collide with, e.g., a local variable called `ConstantBuffer`
        bufferWrapperTypeExpr->scope = parser->outerScope;

        auto bufferVarTypeExpr = parser->astBuilder->create<GenericAppExpr>();
        bufferVarTypeExpr->loc = bufferVarDecl->loc;
        bufferVarTypeExpr->functionExpr = bufferWrapperTypeExpr;
        bufferVarTypeExpr->arguments.add(bufferDataTypeExpr);
        if (additionalTypeArg)
        {
            auto additionalArgExpr = parser->astBuilder->create<VarExpr>();
            additionalArgExpr->scope = parser->outerScope;
            additionalArgExpr->loc = SourceLoc();
            additionalArgExpr->name = getName(parser, *additionalTypeArg);
            bufferVarTypeExpr->arguments.add(additionalArgExpr);
        }
        bufferVarDecl->type.exp = bufferVarTypeExpr;
    }
    else
    {
        bufferVarDecl->type.exp = bufferDataTypeExpr;
    }

    // Any semantics applied to the buffer declaration are taken as applying
    // to the variable instead.
    _parseOptSemantics(parser, bufferVarDecl);

    // The declarations in the body belong to the data type.
    parseDeclBody(parser, bufferDataTypeDecl);

    if (parser->LookAheadToken(TokenType::Identifier) &&
        parser->LookAheadToken(TokenType::Semicolon, 1))
    {
        // If the user specified an explicit name of the buffer var, use it.
        bufferVarDecl->nameAndLoc = ParseDeclName(parser);
        reflectionNameModifier->nameAndLoc = bufferVarDecl->nameAndLoc;
        parser->ReadToken(TokenType::Semicolon);
    }
    else if (
        parser->getSourceLanguage() == SourceLanguage::GLSL &&
        parser->LookAheadToken(TokenType::Identifier) &&
        parser->LookAheadToken(TokenType::LBracket, 1))
    {
        // GLSL bindless buffers are denoted with [] after the name.
        bufferVarDecl->nameAndLoc = ParseDeclName(parser);
        bufferVarDecl->type.exp = parseBracketTypeSuffix(parser, bufferVarDecl->type.exp);
        reflectionNameModifier->nameAndLoc = bufferVarDecl->nameAndLoc;
        parser->ReadToken(TokenType::Semicolon);
    }
    else
    {
        // Otherwise, we need to generate a name for the buffer variable.
        if (parser->options.optionSet.getBoolOption(CompilerOptionName::NoMangle))
        {
            // If no-mangle option is set, use the reflection name as the variable name,
            // and mark all members of the buffer object as no mangle.
            bufferVarDecl->nameAndLoc.name = reflectionNameToken.getName();
            for (auto m : bufferDataTypeDecl->getMembersOfType<VarDecl>())
            {
                addModifier(m, parser->astBuilder->create<ExternCppModifier>());
            }
        }
        else
        {
            bufferVarDecl->nameAndLoc.name = generateName(
                parser,
                "parameterGroup_" + String(reflectionNameToken.getLogicalSpelling()));
        }

        // We also need to make the declaration "transparent" so that their
        // members are implicitly made visible in the parent scope.
        // We achieve this by applying the transparent modifier to the variable.
        auto transparentModifier = parser->astBuilder->create<TransparentModifier>();
        transparentModifier->next = bufferVarDecl->modifiers.first;
        bufferVarDecl->modifiers.first = transparentModifier;

        addModifier(
            bufferVarDecl,
            parser->astBuilder->create<ImplicitParameterGroupVariableModifier>());
        addModifier(
            bufferDataTypeDecl,
            parser->astBuilder->create<ImplicitParameterGroupElementTypeModifier>());
    }

    // Because we are constructing two declarations, we have a thorny
    // issue that were are only supposed to return one.
    // For now we handle this by adding the type declaration to
    // the current scope manually, and then returning the variable
    // declaration.
    //
    // Note: this means that any modifiers that have already been parsed
    // will get attached to the variable declaration, not the type.
    // There might be cases where we need to shuffle things around.

    AddMember(parser->currentScope, bufferDataTypeDecl);

    return bufferVarDecl;
}

static NodeBase* parseHLSLCBufferDecl(Parser* parser, void* /*userData*/)
{
    // Check for GLSL layout qualifiers only when parsing a GLSL translation unit.
    if (parser->getSourceLanguage() == SourceLanguage::GLSL && parser->pendingModifiers)
    {
        auto getLayoutArg = [&](const char* defaultLayout)
        {
            if (auto dataLayoutMod =
                    parser->pendingModifiers->findModifier<GLSLBufferDataLayoutModifier>())
            {
                if (as<GLSLStd140Modifier>(dataLayoutMod))
                    return "Std140DataLayout";
                else if (as<GLSLStd430Modifier>(dataLayoutMod))
                    return "Std430DataLayout";
                else if (as<GLSLScalarModifier>(dataLayoutMod))
                    return "ScalarDataLayout";
            }
            return defaultLayout;
        };

        String layoutType = getLayoutArg("Std140DataLayout");
        return ParseBufferBlockDecl(parser, "ConstantBuffer", &layoutType);
    }

    return ParseBufferBlockDecl(parser, "ConstantBuffer");
}

static NodeBase* parseHLSLCBufferDeclWithLayout(Parser* parser, String layoutType)
{
    return ParseBufferBlockDecl(parser, "ConstantBuffer", &layoutType);
}

static NodeBase* parseHLSLTBufferDecl(Parser* parser, void* /*userData*/)
{
    return ParseBufferBlockDecl(parser, "TextureBuffer");
}

static NodeBase* parseGLSLShaderStorageBufferDecl(Parser* parser, String layoutType)
{
    return ParseBufferBlockDecl(parser, "GLSLShaderStorageBuffer", &layoutType);
}

static NodeBase* parseExtensionDecl(Parser* parser, void* /*userData*/)
{
    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            ExtensionDecl* decl = parser->astBuilder->create<ExtensionDecl>();
            parser->FillPosition(decl);
            decl->targetType = parser->ParseTypeExp();
            parseOptionalInheritanceClause(parser, decl);
            maybeParseGenericConstraints(parser, genericParent);
            parseDeclBody(parser, decl);
            return decl;
        });
}

static NodeBase* parseFuncExtensionDecl(Parser* parser, void* /*userData*/)
{
    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            FuncExtensionDecl* decl = parser->astBuilder->create<FuncExtensionDecl>();
            parser->FillPosition(decl);

            // Parse the target as a higher-order expression via keyword dispatch.
            // e.g. "fwd_diff(foo<T>)" dispatches to parseForwardDifferentiate,
            // "bwd_diff(foo)" dispatches to parseBackwardDifferentiate, etc.
            // We use syntax-decl lookup to avoid hard-coding operator names.
            Expr* targetExpr = nullptr;
            if (!tryParseUsingSyntaxDecl(parser, &targetExpr))
            {
                parser->diagnose(Diagnostics::UnexpectedToken{
                    .tokenType = TokenTypeToString(peekTokenType(parser)),
                    .location = peekToken(parser).getLoc()});
                return decl;
            }
            decl->targetExpr = targetExpr;

            // Parse function signature: (params) -> ReturnType { body }
            FuncDecl* innerFunc = parser->astBuilder->create<FuncDecl>();
            parser->FillPosition(innerFunc);

            parser->PushScope(innerFunc);
            parseModernParamList(parser, innerFunc);
            auto funcScope = parser->currentScope;
            parser->PopScope();

            if (AdvanceIf(parser, "throws"))
            {
                innerFunc->errorType = parser->ParseTypeExp();
            }
            if (AdvanceIf(parser, TokenType::RightArrow))
            {
                innerFunc->returnType = parser->ParseTypeExp();
            }
            maybeParseGenericConstraints(parser, genericParent);

            parser->PushScope(funcScope);
            innerFunc->body = parseOptBody(parser);
            if (auto blockStmt = as<BlockStmt>(innerFunc->body))
                innerFunc->closingSourceLoc = blockStmt->closingSourceLoc;
            else if (auto unparsedStmt = as<UnparsedStmt>(innerFunc->body))
                innerFunc->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
            parser->PopScope();

            // `FuncExtensionDecl` is not a container; semantic checking assigns
            // the parent when it moves this function into the generated extension.
            decl->innerFunc = innerFunc;
            return decl;
        });
}

static NodeBase* parseAssocType(Parser* parser, void*)
{
    AssocTypeDecl* assocTypeDecl = parser->astBuilder->create<AssocTypeDecl>();

    auto nameToken = parser->ReadToken(TokenType::Identifier);
    assocTypeDecl->nameAndLoc = NameLoc(nameToken);
    assocTypeDecl->loc = nameToken.getLoc();

    // An associated type's constraints -- whether written as an inheritance
    // clause (`associatedtype A : IBar`) or a `where` clause
    // (`associatedtype A where A : IBar`) -- are modeled identically: as
    // constraint requirements of the enclosing interface, siblings of the
    // associated type. This mirrors how a generic parameter and its constraints
    // are parallel members of the enclosing `GenericDecl`, and is the same
    // representation produced by a `__constraint` declaration. The two surface
    // forms are therefore exactly equivalent.
    ContainerDecl* constraintTarget = assocTypeDecl;
    if (parser->currentScope)
    {
        if (auto interfaceDecl = as<InterfaceDecl>(parser->currentScope->containerDecl))
            constraintTarget = interfaceDecl;
    }
    parseOptionalGenericConstraints(parser, assocTypeDecl, constraintTarget);
    maybeParseGenericConstraints(parser, constraintTarget);
    parser->ReadToken(TokenType::Semicolon);
    return assocTypeDecl;
}

// Parses an interface-level constraint requirement declared in an interface body:
//
//     __constraint <type> == <type>;   // type-equality requirement
//     __constraint <type> :  <type>;   // subtype requirement
//
// The constraint becomes a direct `GenericTypeConstraintDecl` member of the
// enclosing interface, refining the implicit `This` type and/or associated
// types inherited from base interfaces. For example, in
//
//     interface IDerived : IBase { __constraint DataType == This; }
//
// the subject `DataType` resolves (through `This`) to the associated type
// inherited from `IBase`, and the requirement asserts `This.DataType == This`
// for any type conforming to `IDerived`.
static NodeBase* parseInterfaceConstraintDecl(Parser* parser, void*)
{
    auto constraint = parser->astBuilder->create<GenericTypeConstraintDecl>();
    parser->FillPosition(constraint);

    // `__constraint` is only meaningful as a requirement of an interface (it refines
    // `This` and/or inherited associated types). Restricting it to an interface body is
    // handled centrally by `isDeclAllowed` (a `GenericTypeConstraintDecl` is only
    // permitted under an `InterfaceDecl`); generic-parameter constraints use a different
    // parse path that does not flow through that check, so they are unaffected.

    constraint->sub = parser->ParseTypeExp();
    Token constraintToken;
    if (AdvanceIf(parser, TokenType::OpEql, &constraintToken))
    {
        constraint->isEqualityConstraint = true;
    }
    else
    {
        constraintToken = parser->ReadToken(TokenType::Colon);
    }
    constraint->loc = constraintToken.getLoc();
    constraint->sup = parser->ParseTypeExp();
    parser->ReadToken(TokenType::Semicolon);
    return constraint;
}

static NodeBase* parseAssocFunc(Parser* parser, void*)
{
    // parse a type expression, and then the name of the function
    FuncDecl* funcDecl = parser->astBuilder->create<FuncDecl>();

    auto typeExp = parser->ParseTypeExp();
    funcDecl->funcType = typeExp;

    funcDecl->nameAndLoc = ParseDeclName(parser);

    parser->ReadToken(TokenType::Semicolon);
    return funcDecl;
}

static NodeBase* parseGlobalGenericTypeParamDecl(Parser* parser, void*)
{
    GlobalGenericParamDecl* genParamDecl = parser->astBuilder->create<GlobalGenericParamDecl>();
    auto nameToken = parser->ReadToken(TokenType::Identifier);
    genParamDecl->nameAndLoc = NameLoc(nameToken);
    genParamDecl->loc = nameToken.getLoc();
    parseOptionalGenericConstraints(parser, genParamDecl);
    parser->ReadToken(TokenType::Semicolon);
    return genParamDecl;
}

static NodeBase* parseGlobalGenericValueParamDecl(Parser* parser, void*)
{
    GlobalGenericValueParamDecl* genericParamDecl =
        parser->astBuilder->create<GlobalGenericValueParamDecl>();
    auto nameToken = parser->ReadToken(TokenType::Identifier);
    genericParamDecl->nameAndLoc = NameLoc(nameToken);
    genericParamDecl->loc = nameToken.getLoc();

    if (AdvanceIf(parser, TokenType::Colon))
    {
        genericParamDecl->type = parser->ParseTypeExp();
    }

    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        genericParamDecl->initExpr = parser->ParseInitExpr();
    }

    parser->ReadToken(TokenType::Semicolon);
    return genericParamDecl;
}

static NodeBase* parseInterfaceDecl(Parser* parser, void* /*userData*/)
{
    InterfaceDecl* decl = parser->astBuilder->createInterfaceDecl(parser->tokenReader.peekLoc());
    parser->FillPosition(decl);

    AdvanceIf(parser, TokenType::CompletionRequest);

    decl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            // We allow for an inheritance clause on a `struct`
            // so that it can conform to interfaces.
            parseOptionalInheritanceClause(parser, decl);
            maybeParseGenericConstraints(parser, genericParent);
            parseDeclBody(parser, decl);
            return decl;
        });
}


static NodeBase* parseNamespaceDecl(Parser* parser, void* /*userData*/)
{
    // We start by parsing the name of the namespace that is being opened.
    //
    // We support a qualified name for a namespace declaration:
    //
    //      namespace A.B { ... }
    //
    // which should expand as if the user had written nested
    // namespace declarations:
    //
    //      namespace A { namespace B { ... } }
    //
    auto parentDecl = parser->currentScope->containerDecl;
    SLANG_ASSERT(parentDecl);
    NamespaceDecl* result = nullptr;
    NamespaceDecl* namespaceDecl = nullptr;
    // Each entry of `nestedNamespaceDecls`, and each count in `lookupScopeCount`, stands
    // for one scope pushed below that we pop after the body.
    List<NamespaceDecl*> nestedNamespaceDecls;
    Index lookupScopeCount = 0;
    do
    {
        namespaceDecl = nullptr;
        NameLoc nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
        // Once we have the name for the namespace, we face a challenge:
        // either the namespace hasn't been seen before (in which case
        // we need to create it and start filling it in), or we've seen
        // the same namespace before inside the same module, such that
        // we should be adding the declarations we parse to the existing
        // declarations (so that they share a common scope/parent).
        //
        // In each case we will find a namespace that we want to fill in,
        // but depending on the case we may or may not want to return
        // a declaration to the caller (since they will try to add
        // any non-null pointer we return to the AST).
        //

        // In order to find out what case we are in, we start by looking
        // for a namespace declaration of the same name in the parent
        // declaration.
        //
        {

            // We meed to make sure that the member dictionary of
            // the parent declaration has been built/rebuilt so that
            // lookup by name will work.
            //
            // TODO: The current way we rebuild the member dictionary
            // would make for O(N^2) parsing time in a file that
            // consisted of N back-to-back `namespace`s, since each
            // would trigger a rebuild of the member dictionary that
            // would take O(N) time.
            //

            // There might be multiple members of the same name
            // (if we define a namespace `foo` after an overloaded
            // function `foo` has been defined), and direct member
            // lookup will only give us the first.
            //
            // We will search through the declarations of the name
            // and find the first that is a namespace (if any).
            //
            // Note: we do not issue diagnostics here based on
            // the potential conflicts between these declarations,
            // because we want to do as little semantic analysis
            // as possible in the parser, and we'd rather be
            // as permissive as possible right now.
            //
            for (auto d : parentDecl->getDirectMemberDeclsOfName(nameAndLoc.name))
            {
                namespaceDecl = as<NamespaceDecl>(d);
                if (namespaceDecl)
                    break;
            }

            // If we didn't find a pre-existing namespace, then
            // we will go ahead and create one now.
            //
            if (!namespaceDecl)
            {
                namespaceDecl = parser->astBuilder->create<NamespaceDecl>();
                namespaceDecl->nameAndLoc = nameAndLoc;
                namespaceDecl->loc = nameAndLoc.loc;
                AddMember(parentDecl, namespaceDecl);
                // We push a scope only for the parent of a later component, because the
                // parent of the first component is the scope we are already in.
                if (result)
                {
                    auto parentNamespace = as<NamespaceDecl>(parentDecl);
                    SLANG_ASSERT(parentNamespace);
                    parser->PushScope(parentNamespace);
                    nestedNamespaceDecls.add(parentNamespace);
                }
            }
            else if (result)
            {
                // Consider `namespace A::B { ... }` where both `A` and `B` already
                // exist. The body must see the members of `A`, as it does when the
                // user writes `namespace A { namespace B { ... } }`, so we push a
                // scope for `A`. `A` already owns the scope of one of its own bodies,
                // so this scope serves lookup only.
                parser->pushLookupScope(parentDecl);
                lookupScopeCount++;
            }
        }
        if (!result)
        {
            result = namespaceDecl;
        }
        parentDecl = namespaceDecl;
    } while (AdvanceIf(parser, TokenType::Dot) || AdvanceIf(parser, TokenType::Scope));

    // Now that we have a namespace declaration to fill in
    // (whether a new or existing one), we can parse the
    // `{}`-enclosed body to add declarations as children
    // of the namespace.
    //
    parseDeclBody(parser, namespaceDecl);

    for (auto ns : nestedNamespaceDecls)
    {
        ns->loc = ns->nameAndLoc.loc;
        ns->closingSourceLoc = namespaceDecl->closingSourceLoc;
        parser->PopScope();
    }
    for (Index i = 0; i < lookupScopeCount; i++)
        parser->PopScope();
    return result;
}

static NodeBase* parseUsingDecl(Parser* parser, void* /*userData*/)
{
    UsingDecl* decl = parser->astBuilder->create<UsingDecl>();
    parser->FillPosition(decl);

    // A `using` declaration will need to know about the current
    // scope at the point where it appears, so that it can know
    // the scope it is attempting to extend.
    //
    decl->scope = parser->currentScope;

    // TODO: We may eventually want to support declarations
    // of the form `using <id> = <expr>;` which introduce
    // a shorthand alias for a namespace/type/whatever.
    //
    // For now we are just sticking to the most basic form.

    // As a compatibility feature for programmers used to C++,
    // we allow the `namespace` keyword to come after `using`,
    // where it has no effect.
    //
    if (parser->LookAheadToken("namespace"))
    {
        advanceToken(parser);
    }

    // The entity that is going to be used is identified
    // using an arbitrary expression (although we expect
    // that valid code will not typically use the full
    // freedom of what the expression grammar supports.
    //
    decl->arg = parser->ParseExpression();

    expect(parser, TokenType::Semicolon);

    return decl;
}

static NodeBase* parseIgnoredBlockDecl(Parser* parser, void*)
{
    parser->ReadToken(TokenType::LBrace);
    int remaingingBraceToClose = 1;
    for (;;)
    {
        auto token = parser->ReadToken();
        if (token.getTypeTag() == TokenType::RBrace)
        {
            remaingingBraceToClose--;
            if (remaingingBraceToClose == 0)
                break;
        }
        else if (token.getTypeTag() == TokenType::LBrace)
        {
            remaingingBraceToClose++;
        }
        else if (token.getTypeTag() == TokenType::EndOfFile)
        {
            break;
        }
    }
    auto decl = parser->astBuilder->create<EmptyDecl>();
    parser->FillPosition(decl);
    return decl;
}

static NodeBase* parseTransparentBlockDecl(Parser* parser, void*)
{
    if (parser->currentScope && parser->currentScope->containerDecl)
    {
        parseDeclBody(parser, parser->currentScope->containerDecl);
        return parser->astBuilder->create<EmptyDecl>();
    }
    else
    {
        SLANG_UNEXPECTED("parseTransparentBlock should be called with a valid scope.");
    }
}

static NodeBase* parseFileDecl(Parser* parser, void*)
{
    auto fileDecl = parser->astBuilder->create<FileDecl>();
    parser->FillPosition(fileDecl);
    parseDeclBody(parser, fileDecl);
    return fileDecl;
}

static NodeBase* parseRequireCapabilityDecl(Parser* parser, void*)
{
    auto decl = parser->astBuilder->create<RequireCapabilityDecl>();
    parser->FillPosition(decl);
    List<CapabilityName> capNames;
    while (parser->LookAheadToken(TokenType::Identifier))
    {
        auto capNameToken = parser->ReadToken(TokenType::Identifier);
        CapabilityName capName = findCapabilityName(capNameToken.getLogicalSpelling());
        if (capName != CapabilityName::Invalid)
            capNames.add(capName);
        else
            parser->sink->diagnose(Diagnostics::UnknownCapability{
                .capability = capNameToken.getLogicalSpelling(),
                .location = capNameToken.getLoc()});
        if (AdvanceIf(parser, "+") || AdvanceIf(parser, ","))
            continue;
        break;
    }
    decl->inferredCapabilityRequirements = CapabilitySet(capNames).freeze(parser->astBuilder);
    parser->ReadToken(TokenType::Semicolon);
    return decl;
}

static NodeBase* parseConstructorDecl(Parser* parser, void* /*userData*/)
{
    ConstructorDecl* decl = parser->astBuilder->create<ConstructorDecl>();

    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            // Note: we leave the source location of this decl as invalid, to
            // trigger the fallback logic that fills in the location of the
            // `__init` keyword later.

            parser->PushScope(decl);

            // TODO: we need to make sure that all initializers have
            // the same name, but that this name doesn't conflict
            // with any user-defined names.
            // Giving them a name (rather than leaving it null)
            // ensures that we can use name-based lookup to find
            // all of the initializers on a type (and has
            // the potential to unify initializer lookup with
            // ordinary member lookup).
            decl->nameAndLoc.name = getName(parser, "$init");

            parseParameterList(parser, decl);
            auto funcScope = parser->currentScope;
            parser->PopScope();
            maybeParseGenericConstraints(parser, genericParent);
            parser->PushScope(funcScope);

            decl->body = parseOptBody(parser);

            if (auto blockStmt = as<BlockStmt>(decl->body))
                decl->closingSourceLoc = blockStmt->closingSourceLoc;
            else if (auto unparsedStmt = as<UnparsedStmt>(decl->body))
            {
                if (unparsedStmt->tokens.getCount())
                    decl->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
            }

            parser->PopScope();
            return decl;
        });
}

/// Parse a deinitializer, `__deinit { ... }`, as a member function without parameters.
static NodeBase* parseDeinitDecl(Parser* parser, void* /*userData*/)
{
    // A `DeinitDecl` is a `FuncDecl`, so that checking, lowering and linking treat its body
    // like the body of any other method. The function gets a name that user code cannot spell,
    // so a program cannot call it; the name lets the redeclaration check find a second
    // deinitializer of the same class and gives the function its linkage name. We leave its
    // source location invalid, so that the caller fills in the location of the `__deinit`
    // keyword.
    DeinitDecl* decl = parser->astBuilder->create<DeinitDecl>();
    decl->nameAndLoc.name = getName(parser, "$deinit");

    // A deinitializer has no parameter list, because a program cannot call it. A programmer
    // who knows `__init()` is likely to write `__deinit()`, so we report that form by name, and
    // skip the parentheses so that the body is still checked.
    if (peekTokenType(parser) == TokenType::LParent)
    {
        parser->sink->diagnose(
            Diagnostics::DeinitWithParameterList{.location = peekToken(parser).getLoc()});
        SkipBalancedToken(&parser->tokenReader);
    }

    parser->PushScope(decl);
    if (peekTokenType(parser) == TokenType::LBrace)
    {
        decl->body = parseOptBody(parser);
        if (auto blockStmt = as<BlockStmt>(decl->body))
            decl->closingSourceLoc = blockStmt->closingSourceLoc;
        else if (auto unparsedStmt = as<UnparsedStmt>(decl->body))
        {
            if (unparsedStmt->tokens.getCount())
                decl->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
        }
    }
    else
    {
        // A deinitializer without a body would do nothing, so the body is required.
        parser->ReadToken(TokenType::LBrace);
    }
    parser->PopScope();
    return decl;
}

static AccessorDecl* parseAccessorDecl(Parser* parser)
{
    Modifiers modifiers = ParseModifiers(parser);

    AccessorDecl* decl = nullptr;
    auto loc = peekToken(parser).getLoc();
    auto name = peekToken(parser).getName();
    if (AdvanceIf(parser, "get"))
    {
        decl = parser->astBuilder->create<GetterDecl>();
    }
    else if (AdvanceIf(parser, "set"))
    {
        decl = parser->astBuilder->create<SetterDecl>();
    }
    else if (AdvanceIf(parser, "ref"))
    {
        decl = parser->astBuilder->create<RefAccessorDecl>();
    }
    else
    {
        Unexpected(parser);
        return nullptr;
    }
    decl->loc = loc;
    decl->nameAndLoc.name = name;
    decl->nameAndLoc.loc = loc;

    _addModifiers(decl, modifiers);

    parser->PushScope(decl);

    // A `set` declaration should support declaring an explicit
    // name for the parameter representing the new value.
    //
    // We handle this by supporting an arbitrary parameter list
    // on any accessor, and then assume that semantic checking
    // will diagnose any cases that aren't allowed.
    //
    if (parser->tokenReader.peekTokenType() == TokenType::LParent)
    {
        parseModernParamList(parser, decl);
    }

    if (parser->tokenReader.peekTokenType() == TokenType::LBrace)
    {
        decl->body = parseOptBody(parser);
        if (auto blockStmt = as<BlockStmt>(decl->body))
            decl->closingSourceLoc = blockStmt->closingSourceLoc;
        else if (auto unparsedStmt = as<UnparsedStmt>(decl->body))
        {
            if (unparsedStmt->tokens.getCount())
                decl->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
        }
    }
    else
    {
        decl->closingSourceLoc = parser->tokenReader.peekLoc();
        parser->ReadToken(TokenType::Semicolon);
    }

    parser->PopScope();


    return decl;
}

static void parseStorageDeclBody(Parser* parser, ContainerDecl* decl)
{
    if (AdvanceIf(parser, TokenType::LBrace))
    {
        // We want to parse nested "accessor" declarations
        Token closingToken;
        while (!AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces, &closingToken))
        {
            auto accessor = parseAccessorDecl(parser);
            AddMember(decl, accessor);
        }
        decl->closingSourceLoc = closingToken.getLoc();
    }
    else
    {
        decl->closingSourceLoc = parser->tokenReader.peekLoc();

        parser->ReadToken(TokenType::Semicolon);

        // empty body should be treated like `{ get; }`
    }
}

static NodeBase* parseSubscriptDecl(Parser* parser, void* /*userData*/)
{
    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            SubscriptDecl* decl = parser->astBuilder->create<SubscriptDecl>();
            parser->FillPosition(decl);
            parser->PushScope(decl);

            decl->nameAndLoc.name = getSubscriptOperatorName(parser->astBuilder);

            parseParameterList(parser, decl);

            if (AdvanceIf(parser, TokenType::RightArrow))
            {
                decl->returnType = parser->ParseTypeExp();
            }
            else
            {
                parser->diagnose(Diagnostics::SubscriptMustHaveReturnType{.location = decl->loc});
                decl->returnType.exp = parser->astBuilder->create<IncompleteExpr>();
            }

            auto funcScope = parser->currentScope;
            parser->PopScope();
            maybeParseGenericConstraints(parser, genericParent);
            parser->PushScope(funcScope);

            parseStorageDeclBody(parser, decl);

            parser->PopScope();
            return decl;
        });
}

/// Peek in the token stream and return `true` if it looks like a modern-style variable
/// declaration is coming up.
static bool _peekModernStyleVarDecl(Parser* parser)
{
    // A modern-style variable declaration always starts with an identifier
    if (peekTokenType(parser) != TokenType::Identifier)
        return false;

    switch (peekTokenType(parser, 1))
    {
    default:
        return false;

    case TokenType::Colon:
    case TokenType::Comma:
    case TokenType::RParent:
    case TokenType::RBrace:
    case TokenType::RBracket:
    case TokenType::LBrace:
        return true;
    }
}

static NodeBase* parsePropertyDecl(Parser* parser, void* /*userData*/)
{
    PropertyDecl* decl = parser->astBuilder->create<PropertyDecl>();
    parser->PushScope(decl);

    // We want to support property declarations with two
    // different syntaxes.
    //
    // First, we want to support a syntax that is consistent
    // with C-style ("traditional") variable declarations:
    //
    //                int myVar = 2;
    //      proprerty int myProp { ... }
    //
    // Second we want to support a syntax that is
    // consistent with `let` and `var` declarations:
    //
    //      let      myVar  : int = 2;
    //      property myProp : int { ... }
    //
    // The latter case is more constrained, and we will
    // detect with two tokens of lookahead. If the
    // next token (after `property`) is an identifier,
    // and the token after that is a colon (`:`), then
    // we assume we are in the `let`/`var`-style case.
    //
    if (_peekModernStyleVarDecl(parser))
    {
        parser->FillPosition(decl);
        decl->nameAndLoc = expectIdentifier(parser);
        expect(parser, TokenType::Colon);
        decl->type = parser->ParseTypeExp();
    }
    else
    {
        // The traditional syntax requires a bit more
        // care to parse, since it needs to support
        // C declarator syntax.
        //
        DeclaratorInfo declaratorInfo;
        declaratorInfo.typeSpec = parser->ParseType();

        auto declarator = parseDeclarator(parser, kDeclaratorParseOptions_None);
        UnwrapDeclarator(parser, declarator, &declaratorInfo);

        // TODO: We might want to handle the case where the
        // resulting declarator is not valid to use for
        // declaring a property (e.g., it has function parameters).

        decl->nameAndLoc = declaratorInfo.nameAndLoc;
        decl->type = TypeExp(declaratorInfo.typeSpec);
        decl->loc = decl->nameAndLoc.loc;
    }

    parseStorageDeclBody(parser, decl);

    parser->PopScope();
    return decl;
}

// Parse a typed accessor for a semantic declaration:
// "[modifiers] get : <type>;" or "[modifiers] set : <type>;"
static Decl* parseSemanticAccessorDecl(Parser* parser)
{
    Modifiers modifiers = ParseModifiers(parser);

    Decl* decl = nullptr;
    auto loc = peekToken(parser).getLoc();
    auto name = peekToken(parser).getName();

    if (AdvanceIf(parser, "get"))
    {
        auto getter = parser->astBuilder->create<SemanticGetterDecl>();
        expect(parser, TokenType::Colon);
        getter->type = parser->ParseTypeExp();
        decl = getter;
    }
    else if (AdvanceIf(parser, "set"))
    {
        auto setter = parser->astBuilder->create<SemanticSetterDecl>();
        expect(parser, TokenType::Colon);
        setter->type = parser->ParseTypeExp();
        decl = setter;
    }
    else
    {
        Unexpected(parser);
        return nullptr;
    }

    decl->loc = loc;
    decl->nameAndLoc.name = name;
    decl->nameAndLoc.loc = loc;

    _addModifiers(decl, modifiers);

    parser->ReadToken(TokenType::Semicolon);

    return decl;
}

// Parse the body of a semantic declaration: { [accessor]* }
static void parseSemanticDeclBody(Parser* parser, SemanticDecl* decl)
{
    if (AdvanceIf(parser, TokenType::LBrace))
    {
        Token closingToken;
        while (!AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces, &closingToken))
        {
            auto accessor = parseSemanticAccessorDecl(parser);
            if (accessor)
                AddMember(decl, accessor);
        }
        decl->closingSourceLoc = closingToken.getLoc();
    }
    else
    {
        parser->sink->diagnose(Diagnostics::UnexpectedToken{
            .tokenType = TokenTypeToString(peekToken(parser).getTypeTag()),
            .location = parser->tokenReader.peekLoc()});
    }
}

// Parse a semantic declaration: "semantic <name> { [accessor]* }"
static NodeBase* parseSemanticDecl(Parser* parser, void* /*userData*/)
{
    SemanticDecl* decl = parser->astBuilder->create<SemanticDecl>();
    parser->FillPosition(decl);
    parser->PushScope(decl);

    // Expect an identifier for the semantic name
    decl->nameAndLoc = expectIdentifier(parser);

    parseSemanticDeclBody(parser, decl);

    parser->PopScope();
    return decl;
}

static void parseModernVarDeclBaseCommon(Parser* parser, VarDeclBase* decl)
{
    parser->FillPosition(decl);
    decl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
    maybeDiagnoseKeywordUsedAsName(parser, decl->nameAndLoc);

    if (AdvanceIf(parser, TokenType::Colon))
    {
        decl->type = parser->ParseTypeExp();
    }

    auto modifiers = _parseOptSemantics(parser);
    _addModifiers(decl, modifiers);

    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        decl->initExpr = parser->ParseInitExpr();
    }
}

static void parseModernVarDeclCommon(Parser* parser, VarDecl* decl)
{
    parseModernVarDeclBaseCommon(parser, decl);
    expect(parser, TokenType::Semicolon);
}

static NodeBase* parseLetDecl(Parser* parser, void* /*userData*/)
{
    LetDecl* decl = parser->astBuilder->create<LetDecl>();
    parseModernVarDeclCommon(parser, decl);
    return decl;
}

static NodeBase* parseVarDecl(Parser* parser, void* /*userData*/)
{
    VarDecl* decl = parser->astBuilder->create<VarDecl>();
    parseModernVarDeclCommon(parser, decl);
    return decl;
}

/// Parse the common structured of a traditional-style parameter declaration (excluding the
/// trailing semicolon)
static void _parseTraditionalParamDeclCommonBase(
    Parser* parser,
    VarDeclBase* decl,
    DeclaratorParseOptions options = kDeclaratorParseOptions_None)
{
    DeclaratorInfo declaratorInfo;
    declaratorInfo.typeSpec = parser->ParseType();

    InitDeclarator initDeclarator = parseInitDeclarator(parser, options);
    UnwrapDeclarator(parser, initDeclarator, &declaratorInfo);

    // Assume it is a variable-like declarator
    CompleteVarDecl(parser, decl, declaratorInfo);
}

static ParamDecl* parseModernParamDecl(Parser* parser)
{
    // TODO: For "modern" parameters, we should probably
    // not allow arbitrary keyword-based modifiers (only allowing
    // `[attribute]`s), and should require that direction modifiers
    // like `in`, `out`, and `in out`/`inout` be applied to the
    // type (after the colon).
    //
    auto modifiers = ParseModifiers(parser, LookupMask::SyntaxDecl);

    // We want to allow both "modern"-style and traditional-style
    // parameters to appear in any modern-style parameter list,
    // in order to allow programmers the flexibility to code in
    // a way that feels natural and not run into lots of
    // errors.
    //
    if (_peekModernStyleVarDecl(parser))
    {
        ParamDecl* decl = parser->astBuilder->create<ModernParamDecl>();
        decl->modifiers = modifiers;
        parseModernVarDeclBaseCommon(parser, decl);
        return decl;
    }
    else
    {
        ParamDecl* decl = parser->astBuilder->create<ParamDecl>();
        decl->modifiers = modifiers;
        _parseTraditionalParamDeclCommonBase(parser, decl);
        return decl;
    }
}

static void parseModernParamList(Parser* parser, CallableDecl* decl)
{
    parser->ReadToken(TokenType::LParent);

    while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
    {
        AddMember(decl, parseModernParamDecl(parser));
        if (AdvanceIf(parser, TokenType::RParent))
            break;
        parser->ReadToken(TokenType::Comma);
    }
}

static NodeBase* parseFuncDecl(Parser* parser, void* /*userData*/)
{
    FuncDecl* decl = parser->astBuilder->create<FuncDecl>();

    parser->FillPosition(decl);
    decl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));

    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            parser->PushScope(decl);
            parseModernParamList(parser, decl);
            parseOptionalCppStyleTrailingReceiverParamConstModifier(parser, decl);
            auto funcScope = parser->currentScope;
            parser->PopScope();
            if (AdvanceIf(parser, "throws"))
            {
                decl->errorType = parser->ParseTypeExp();
            }
            if (AdvanceIf(parser, TokenType::RightArrow))
            {
                decl->returnType = parser->ParseTypeExp();
            }
            maybeParseGenericConstraints(parser, genericParent);
            parser->PushScope(funcScope);
            decl->body = parseOptBody(parser);
            if (auto blockStmt = as<BlockStmt>(decl->body))
                decl->closingSourceLoc = blockStmt->closingSourceLoc;
            else if (auto unparsedStmt = as<UnparsedStmt>(decl->body))
            {
                if (unparsedStmt->tokens.getCount())
                    decl->closingSourceLoc = unparsedStmt->tokens.getLast().getLoc();
            }
            parser->PopScope();
            return decl;
        });
}

NodeBase* parseTypeDef(Parser* parser, void* /*userData*/)
{
    TypeDefDecl* typeDefDecl = parser->astBuilder->create<TypeDefDecl>();

    // Parse the base type. `ParseTypeExpAllowDecl` already consumes any leading
    // array suffix, so the leading-array form `typedef int[2] arr;` arrives here
    // with `type` fully formed.
    auto type = parser->ParseTypeExpAllowDecl();

    // Parse the alias name through the shared declarator machinery rather than a bare
    // identifier read. This accepts the full non-abstract declarator that variable
    // declarations accept -- a name plus trailing `[N]` array suffixes, and the prefix `*`
    // pointer / parenthesized declarator forms -- so the C-style `typedef int arr[2];` now
    // parses where the old `ReadToken(Identifier)` rejected it. We use the bare declarator,
    // not parseInitDeclarator, because a typedef takes no initializer or semantics.
    //
    // UnwrapDeclarator folds the declarator suffixes onto the base type with C
    // array-variable semantics: `typedef int m[A][B];` yields Array<Array<int, B>, A> -- the
    // same type as the variable `int m[A][B];`. For a single dimension that equals the
    // leading form `typedef int[N] arr;`; for multiple dimensions the trailing form is the
    // transpose of the leading form (which wraps left-to-right), so the two are not
    // interchangeable beyond one dimension.
    DeclaratorInfo declaratorInfo;
    declaratorInfo.typeSpec = type.exp;
    auto declarator = parseDeclarator(parser, kDeclaratorParseOptions_None);
    UnwrapDeclarator(parser, declarator, &declaratorInfo);

    typeDefDecl->loc = declaratorInfo.nameAndLoc.loc;
    typeDefDecl->nameAndLoc = declaratorInfo.nameAndLoc;
    typeDefDecl->type = TypeExp(declaratorInfo.typeSpec);

    AdvanceIf(parser, TokenType::Semicolon);

    return typeDefDecl;
}

static NodeBase* parseTypeAliasDecl(Parser* parser, void* /*userData*/)
{
    TypeAliasDecl* decl = parser->astBuilder->create<TypeAliasDecl>();

    parser->FillPosition(decl);
    decl->nameAndLoc = NameLoc(parser->ReadToken(TokenType::Identifier));
    // `parseTypeDef` reaches the keyword-name warning via the shared declarator
    // machinery, but this `typealias` path reads the alias name directly, so warn
    // here too (e.g. `typealias struct = int;`).
    maybeDiagnoseKeywordUsedAsName(parser, decl->nameAndLoc);

    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            maybeParseGenericConstraints(parser, genericParent);
            if (expect(parser, TokenType::OpAssign))
            {
                decl->type = parser->ParseTypeExp();
            }
            expect(parser, TokenType::Semicolon);
            return decl;
        });
}

// This is a catch-all syntax-construction callback to handle cases where
// a piece of syntax is fully defined by the keyword to use, along with
// the class of AST node to construct.
NodeBase* parseSimpleSyntax(Parser* parser, void* userData)
{
    SyntaxClassBase syntaxClass((SyntaxClassInfo*)userData);
    return (NodeBase*)syntaxClass.createInstanceImpl(parser->astBuilder);
}

// Parse a declaration of a keyword that can be used to define further syntax.
static NodeBase* parseSyntaxDecl(Parser* parser, void* /*userData*/)
{
    // Right now the basic form is:
    //
    // syntax <name:id> [: <syntaxClass:id>] [= <existingKeyword:id>];
    //
    // - `name` gives the name of the keyword to define.
    // - `syntaxClass` is the name of an AST node class that we expect
    //   this syntax to construct when parsed.
    // - `existingKeyword` is the name of an existing keyword that
    //   the new syntax should be an alias for.

    // First we parse the keyword name.
    auto nameAndLoc = expectIdentifier(parser);

    // Next we look for a clause that specified the AST node class.
    SyntaxClass<NodeBase> syntaxClass;
    if (AdvanceIf(parser, TokenType::Colon))
    {
        // User is specifying the class that should be construted
        auto classNameAndLoc = expectIdentifier(parser);

        syntaxClass = parser->astBuilder->findSyntaxClass(classNameAndLoc.name);
    }

    // If the user specified a syntax class, then we will default
    // to the `parseSimpleSyntax` callback that will just construct
    // an instance of that type to represent the keyword in the AST.
    SyntaxParseCallback parseCallback = &parseSimpleSyntax;
    void* parseUserData = (void*)syntaxClass.getInfo();

    // Next we look for an initializer that will make this keyword
    // an alias for some existing keyword.
    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        auto existingKeywordNameAndLoc = expectIdentifier(parser);

        auto existingSyntax = tryLookUpSyntaxDecl(parser, existingKeywordNameAndLoc.name);
        if (!existingSyntax)
        {
            // TODO: diagnose: keyword did not name syntax
        }
        else
        {
            // The user is expecting us to parse our new syntax like
            // the existing syntax given, so we need to override
            // the callback.
            parseCallback = existingSyntax->parseCallback;
            parseUserData = existingSyntax->parseUserData;

            // If we don't already have a syntax class specified, then
            // we will crib the one from the existing syntax, to ensure
            // that we are creating a drop-in alias.
            if (!syntaxClass)
                syntaxClass = existingSyntax->syntaxClass;
        }
    }

    // It is an error if the user didn't give us either an existing keyword
    // to use to the define the callback, or a valid AST node class to construct.
    //
    // TODO: down the line this should be expanded so that the user can reference
    // an existing *function* to use to parse the chosen syntax.
    if (!syntaxClass)
    {
        // TODO: diagnose: either a type or an existing keyword needs to be specified
    }

    expect(parser, TokenType::Semicolon);

    // TODO: skip creating the declaration if anything failed, just to not screw things
    // up for downstream code?

    SyntaxDecl* syntaxDecl = parser->astBuilder->create<SyntaxDecl>();
    syntaxDecl->nameAndLoc = nameAndLoc;
    syntaxDecl->loc = nameAndLoc.loc;
    syntaxDecl->syntaxClass = syntaxClass;
    syntaxDecl->parseCallback = parseCallback;
    syntaxDecl->parseUserData = parseUserData;
    return syntaxDecl;
}

// A parameter declaration in an attribute declaration.
//
// We are going to use `name: type` syntax just for simplicty, and let the type
// be optional, because we don't actually need it in all cases.
//
static ParamDecl* parseAttributeParamDecl(Parser* parser)
{
    auto nameAndLoc = expectIdentifier(parser);

    ParamDecl* paramDecl = parser->astBuilder->create<ParamDecl>();
    paramDecl->nameAndLoc = nameAndLoc;

    if (AdvanceIf(parser, TokenType::Colon))
    {
        paramDecl->type = parser->ParseTypeExp();
    }

    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        paramDecl->initExpr = parser->ParseInitExpr();
    }

    return paramDecl;
}

// Return the declaration kind whose nesting rules apply to `declType`.
//
// HACK: We report struct subclasses as `StructDecl` because `isDeclAllowed` uses
// exact `ASTNodeType` checks instead of ranges that account for subclasses.
// For example, both nodes in HLSL `class Outer { class Inner { int x; }; };`
// must be checked as structs. The AST nodes themselves keep their actual types.
// We report a `DeinitDecl` as `FuncDecl` for the same reason: `__deinit { ... }` may appear
// where a member function may, and its body may declare what the body of a function may.
// TODO (#13499): Declaration nesting validity belongs in semantic checking, not the parser.
static ASTNodeType getDeclTypeForNestingValidity(ASTNodeType declType)
{
    if (SyntaxClass<NodeBase>(declType).isSubClassOf<StructDecl>())
        return ASTNodeType::StructDecl;
    if (SyntaxClass<NodeBase>(declType).isSubClassOf<FuncDecl>())
        return ASTNodeType::FuncDecl;
    return declType;
}

static bool shouldDeclBeCheckedForNestingValidity(ASTNodeType declType)
{
    switch (declType)
    {
    case ASTNodeType::ExtensionDecl:
    case ASTNodeType::StructDecl:
    case ASTNodeType::ClassDecl:
    case ASTNodeType::GLSLInterfaceBlockDecl:
    case ASTNodeType::EnumDecl:
    case ASTNodeType::InterfaceDecl:
    case ASTNodeType::ConstructorDecl:
    case ASTNodeType::AccessorDecl:
    case ASTNodeType::GetterDecl:
    case ASTNodeType::SetterDecl:
    case ASTNodeType::RefAccessorDecl:
    case ASTNodeType::FuncDecl:
    case ASTNodeType::SubscriptDecl:
    case ASTNodeType::PropertyDecl:
    case ASTNodeType::NamespaceDecl:
    case ASTNodeType::ModuleDecl:
    case ASTNodeType::FileDecl:
    case ASTNodeType::GenericDecl:
    case ASTNodeType::VarDecl:
    case ASTNodeType::LetDecl:
    case ASTNodeType::TypeDefDecl:
    case ASTNodeType::TypeAliasDecl:
    case ASTNodeType::UsingDecl:
    case ASTNodeType::ImportDecl:
    case ASTNodeType::IncludeDeclBase:
    case ASTNodeType::IncludeDecl:
    case ASTNodeType::ImplementingDecl:
    case ASTNodeType::ModuleDeclarationDecl:
    case ASTNodeType::AssocTypeDecl:
    case ASTNodeType::GenericTypeConstraintDecl:
    case ASTNodeType::GenericVariadicPackCountConstraintDecl:
        return true;
    default:
        return false;
    }
}

// Can a decl of `declType` be allowed as a children of `parentType`?
static bool isDeclAllowed(bool languageServer, ASTNodeType parentType, ASTNodeType declType)
{
    parentType = getDeclTypeForNestingValidity(parentType);
    declType = getDeclTypeForNestingValidity(declType);

    // If decl is not known as a decl that can be written by the user (e.g. a synthesized decl
    // type), then we just allow it.
    if (!shouldDeclBeCheckedForNestingValidity(declType))
        return true;

    switch (parentType)
    {
    case ASTNodeType::ExtensionDecl:
        switch (declType)
        {
        case ASTNodeType::FuncDecl:
        case ASTNodeType::SubscriptDecl:
        case ASTNodeType::PropertyDecl:
        case ASTNodeType::TypeAliasDecl:
        case ASTNodeType::TypeDefDecl:
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
        case ASTNodeType::StructDecl:
        case ASTNodeType::ClassDecl:
        case ASTNodeType::EnumDecl:
        case ASTNodeType::GenericDecl:
        case ASTNodeType::ConstructorDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::StructDecl:
    case ASTNodeType::ClassDecl:
    case ASTNodeType::EnumDecl:
        switch (declType)
        {
        case ASTNodeType::FuncDecl:
        case ASTNodeType::SubscriptDecl:
        case ASTNodeType::PropertyDecl:
        case ASTNodeType::TypeAliasDecl:
        case ASTNodeType::TypeDefDecl:
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
        case ASTNodeType::StructDecl:
        case ASTNodeType::ClassDecl:
        case ASTNodeType::EnumDecl:
        case ASTNodeType::EnumCaseDecl:
        case ASTNodeType::GenericDecl:
        case ASTNodeType::ConstructorDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::InterfaceDecl:
        switch (declType)
        {
        case ASTNodeType::FuncDecl:
        case ASTNodeType::SubscriptDecl:
        case ASTNodeType::PropertyDecl:
        case ASTNodeType::AssocTypeDecl:
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
        case ASTNodeType::GenericDecl:
        case ASTNodeType::ConstructorDecl:
        // A `__constraint` (and a relocated `associatedtype A : I` / `where` bound) is a
        // requirement of the enclosing interface.
        case ASTNodeType::GenericTypeConstraintDecl:
        case ASTNodeType::GenericVariadicPackCountConstraintDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::GLSLInterfaceBlockDecl:
        switch (declType)
        {
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::ConstructorDecl:
    case ASTNodeType::AccessorDecl:
    case ASTNodeType::GetterDecl:
    case ASTNodeType::SetterDecl:
    case ASTNodeType::RefAccessorDecl:
    case ASTNodeType::FuncDecl:
        switch (declType)
        {
        case ASTNodeType::TypeAliasDecl:
        case ASTNodeType::TypeDefDecl:
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
        case ASTNodeType::StructDecl:
        case ASTNodeType::ClassDecl:
        case ASTNodeType::EnumDecl:
        case ASTNodeType::GenericDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::SubscriptDecl:
    case ASTNodeType::PropertyDecl:
        switch (declType)
        {
        case ASTNodeType::AccessorDecl:
        case ASTNodeType::GetterDecl:
        case ASTNodeType::SetterDecl:
        case ASTNodeType::RefAccessorDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::ModuleDecl:
    case ASTNodeType::FileDecl:
    case ASTNodeType::NamespaceDecl:
        switch (declType)
        {
        case ASTNodeType::ImplementingDecl:
            return parentType == ASTNodeType::FileDecl ||
                   languageServer && parentType == ASTNodeType::ModuleDecl;
        case ASTNodeType::ModuleDeclarationDecl:
            return parentType == ASTNodeType::ModuleDecl ||
                   languageServer && parentType == ASTNodeType::FileDecl;
        case ASTNodeType::NamespaceDecl:
        case ASTNodeType::FileDecl:
        case ASTNodeType::UsingDecl:
        case ASTNodeType::ImportDecl:
        case ASTNodeType::IncludeDecl:
        case ASTNodeType::GenericDecl:
        case ASTNodeType::VarDecl:
        case ASTNodeType::LetDecl:
        case ASTNodeType::TypeDefDecl:
        case ASTNodeType::TypeAliasDecl:
        case ASTNodeType::FuncDecl:
        case ASTNodeType::SubscriptDecl:
        case ASTNodeType::PropertyDecl:
        case ASTNodeType::StructDecl:
        case ASTNodeType::ClassDecl:
        case ASTNodeType::EnumDecl:
        case ASTNodeType::InterfaceDecl:
        case ASTNodeType::GLSLInterfaceBlockDecl:
        case ASTNodeType::ExtensionDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::GenericDecl:
        switch (declType)
        {
        case ASTNodeType::StructDecl:
        case ASTNodeType::ClassDecl:
        case ASTNodeType::EnumDecl:
        case ASTNodeType::InterfaceDecl:
        case ASTNodeType::FuncDecl:
        case ASTNodeType::ConstructorDecl:
        case ASTNodeType::TypeAliasDecl:
        case ASTNodeType::TypeDefDecl:
        case ASTNodeType::ExtensionDecl:
        case ASTNodeType::SubscriptDecl:
        // A generic's `where` / `<T : I>` constraints are siblings of its parameters.
        case ASTNodeType::GenericTypeConstraintDecl:
        case ASTNodeType::GenericVariadicPackCountConstraintDecl:
            return true;
        default:
            return false;
        }
    case ASTNodeType::VarDecl:
    case ASTNodeType::LetDecl:
    case ASTNodeType::TypeDefDecl:
    case ASTNodeType::TypeAliasDecl:
    case ASTNodeType::UsingDecl:
    case ASTNodeType::ImportDecl:
    case ASTNodeType::IncludeDecl:
    case ASTNodeType::ImplementingDecl:
    case ASTNodeType::ModuleDeclarationDecl:
    case ASTNodeType::AssocTypeDecl:
        return true;
    default:
        return true;
    }
}

// Parse declaration of a name to be used for resolving `[attribute(...)]` style modifiers.
//
// These are distinct from `syntax` declarations, because their names don't get added
// to the current scope using their default name.
//
// Also, attribute-specific code doesn't get invokved during parsing. We always parse
// using the default attribute-parsing logic and then all specialized behavior takes
// place during semantic checking.
//
static NodeBase* parseAttributeSyntaxDecl(Parser* parser, void* /*userData*/)
{
    // Right now the basic form is:
    //
    // attribute_syntax <name:id> : <syntaxClass:id>;
    //
    // - `name` gives the name of the attribute to define.
    // - `syntaxClass` is the name of an AST node class that we expect
    //   this attribute to create when checked.
    // - `existingKeyword` is the name of an existing keyword that
    //   the new syntax should be an alias for.

    expect(parser, TokenType::LBracket);

    // First we parse the attribute name.
    auto nameAndLoc = expectIdentifier(parser);

    AttributeDecl* attrDecl = parser->astBuilder->create<AttributeDecl>();
    if (AdvanceIf(parser, TokenType::LParent))
    {
        while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
        {
            auto param = parseAttributeParamDecl(parser);

            AddMember(attrDecl, param);

            if (AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
                break;

            expect(parser, TokenType::Comma);
        }
    }

    expect(parser, TokenType::RBracket);

    // TODO: we should allow parameters to be specified here, to cut down
    // on the amount of per-attribute-type logic that has to occur later.

    // Next we look for a clause that specified the AST node class.
    SyntaxClass<NodeBase> syntaxClass;
    if (AdvanceIf(parser, TokenType::Colon))
    {
        // User is specifying the class that should be construted
        auto classNameAndLoc = expectIdentifier(parser);
        syntaxClass = parser->astBuilder->findSyntaxClass(classNameAndLoc.name);

        SLANG_ASSERT(syntaxClass);
    }
    else
    {
        // For now we don't support the alternative approach where
        // an existing piece of syntax is named to provide the parsing
        // support.

        // TODO: diagnose: a syntax class must be specified.
    }

    expect(parser, TokenType::Semicolon);

    // TODO: skip creating the declaration if anything failed, just to not screw things
    // up for downstream code?

    attrDecl->nameAndLoc = nameAndLoc;
    attrDecl->loc = nameAndLoc.loc;
    attrDecl->syntaxClass = syntaxClass;
    return attrDecl;
}

static void addSpecialGLSLModifiersBasedOnType(Parser* parser, Decl* decl, Modifiers* modifiers)
{
    auto varDeclBase = as<VarDeclBase>(decl);
    if (!varDeclBase)
        return;
    auto declRefExpr = as<DeclRefExpr>(varDeclBase->type.exp);
    if (!declRefExpr)
        return;

    AttributeBase* bindingMod = modifiers->findModifier<GLSLBindingAttribute>();
    if (!bindingMod)
    {
        bindingMod = modifiers->findModifier<UncheckedGLSLBindingLayoutAttribute>();
    }
    if (!bindingMod)
    {
        return;
    }

    // here is a problem; we link types into a literal in IR stage post parse
    // but, order (top down) mattter when parsing atomic_uint offset
    // more over, we can have patterns like: offset = 20, no offset [+4], offset = 16.
    // Therefore we must parse all in order. The issue then is we will struggle to
    // subsitute atomic_uint for storage buffers...
    if (auto name = declRefExpr->name)
    {
        if (name->text.equals("atomic_uint"))
        {
            if (!modifiers->findModifier<UncheckedGLSLOffsetLayoutAttribute>())
            {
                auto* modifier = parser->astBuilder->create<GLSLImplicitOffsetLayoutAttribute>();
                modifier->loc = bindingMod->loc; // has no location in file, set to parent

                Modifiers newModifier;
                newModifier.first = modifier;
                _addModifiers(decl, newModifier);
            }
        }
    }
}

// Create a shadow variable for a uniform parameter when HLSL compatibility is enabled.
//
// Requires `decl->parentDecl` to identify a non-generic lexical scope, with `decl` not yet
// inserted into lookup. Returns `nullptr` for non-HLSL input, a disabled option, or a declaration
// that is not a mutable uniform shader parameter. On success, this function copies visibility,
// transfers `__transparent`, and renames the parameter while recording its original name.
// The caller inserts both declarations into that scope and assigns the shadow's lexical parent.
static UniformParameterShadowVarDecl* createUniformParameterShadowVarIfNeeded(
    Parser* parser,
    Decl* decl)
{
    // We only apply uniform parameter shadowing to HLSL declarations.
    if (parser->getSourceLanguage() != SourceLanguage::HLSL)
        return nullptr;

    // Global uniform shader parameters are immutable unless legacy compatibility is enabled.
    if (!parser->options.optionSet.getBoolOption(
            CompilerOptionName::EnableExtendedHLSLBackwardsCompatibility))
        return nullptr;

    // We first determine whether the declaration is a uniform shader parameter.
    // `CompleteDecl` has assigned its lexical parent, so `isGlobalShaderParameter` can
    // distinguish file and namespace parameters from local variables and members.
    auto parameter = as<VarDecl>(decl);
    if (!parameter)
        return nullptr;
    if (!isGlobalShaderParameter(parameter))
        return nullptr;

    // An explicitly immutable declaration must remain immutable in compatibility mode.
    // We check both `const` and `let` before constructing a shadow variable.
    if (parameter->hasModifier<ConstModifier>())
        return nullptr;
    if (as<LetDecl>(parameter))
        return nullptr;

    // We now construct the variable that lookup will find in place of the parameter.
    auto shadowVar = parser->astBuilder->create<UniformParameterShadowVarDecl>();
    shadowVar->loc = parameter->loc;
    shadowVar->nameAndLoc = parameter->nameAndLoc;
    shadowVar->uniformParameter = parameter;

    // We need to choose modifiers for the shadow. It replaces the parameter for lookup, so
    // lookup must apply the parameter's visibility to the shadow declaration.
    if (auto visibility = parameter->findModifier<VisibilityModifier>())
    {
        addModifier(
            shadowVar,
            as<VisibilityModifier>(parser->astBuilder->createByNodeType(visibility->astNodeType)));
    }
    // We leave binding and layout modifiers on the underlying parameter. They affect the
    // program's binary interface and reflection; the shadow is only used in its implementation.

    // The parser desugars a legacy `cbuffer` into a variable with the `__transparent` modifier.
    // With this modifier, lookup in the containing scope can find members of the variable.
    // We want lookup to find members of the shadow, so we transfer the modifier to it.
    if (auto transparent = parameter->findModifier<TransparentModifier>())
    {
        removeModifier(parameter, transparent);
        // `removeModifier` unlinks the modifier without clearing `next`. We detach that link
        // so that `addModifier` transfers only `__transparent`, leaving later modifiers in place.
        transparent->next = nullptr;
        addModifier(shadowVar, transparent);
    }

    // Both declarations will enter the same scope, so we rename the parameter to leave its
    // original name available for the shadow. Reflection and diagnostics must still identify
    // the parameter by its original name; legacy `cbuffer` parsing already records that name.
    if (!parameter->hasModifier<ParameterGroupReflectionName>())
    {
        auto reflectionName = parser->astBuilder->create<ParameterGroupReflectionName>();
        reflectionName->nameAndLoc = parameter->nameAndLoc;
        addModifier(parameter, reflectionName);
    }
    // We use an internal name containing `$`, which the lexer does not accept in identifiers.
    // A later user declaration therefore cannot collide with the renamed parameter.
    parameter->nameAndLoc.name =
        getName(parser, "$uniformParameter_" + getText(parameter->getName()));
    return shadowVar;
}

/// Attach an `HLSLForLoopInitializerAttribute` to a variable in the current initializer.
///
/// We record the initializer's container in `Parser::hlslForLoopInitializerContainer`.
/// A type or lambda inside an initializer can introduce declarations in nested containers.
/// We exclude those declarations by requiring the variable's parent to be the recorded container.
static void addHLSLForLoopInitializerAttributeIfNeeded(Parser* parser, Decl* decl)
{
    auto initializerContainer = parser->hlslForLoopInitializerContainer;
    if (!initializerContainer)
        return;
    if (decl->parentDecl != initializerContainer)
        return;
    auto varDecl = as<VarDecl>(decl);
    if (!varDecl)
        return;

    auto attribute = parser->astBuilder->create<HLSLForLoopInitializerAttribute>();
    attribute->loc = varDecl->loc;
    addModifier(varDecl, attribute);
}

// Finish up work on a declaration that was parsed.
static void CompleteDecl(
    Parser* parser,
    Decl* decl,
    ContainerDecl* containerDecl,
    Modifiers modifiers,
    Scope* modifierScope)
{
    // Add any modifiers we parsed before the declaration to the list
    // of modifiers on the declaration itself.
    //
    // We need to be careful, because if `decl` is a generic declaration,
    // then we really want the modifiers to apply to the inner declaration.
    //
    Decl* declToModify = decl;
    if (auto genericDecl = as<GenericDecl>(decl))
    {
        // If `decl` is a generic decl, hookup modifierScope to be nested inside
        // the generic decl's scope, so that generic parameters can be accessible
        // from the modifiers.
        if (modifierScope)
        {
            modifierScope->containerDecl = genericDecl;
            if (genericDecl->ownedScope)
                modifierScope->parent = genericDecl->ownedScope->parent;
        }
        declToModify = genericDecl->inner;
    }

    if (as<ModuleDeclarationDecl>(decl))
    {
        // Modifiers on module declaration should be added to the module itself.
        auto moduleDecl = getModuleDecl(containerDecl);
        if (moduleDecl)
        {
            _addModifiers(moduleDecl, modifiers);
        }
    }
    else
    {
        if (parser->getSourceLanguage() == SourceLanguage::GLSL)
        {
            addSpecialGLSLModifiersBasedOnType(parser, declToModify, &modifiers);
        }
        _addModifiers(declToModify, modifiers);
    }

    if (containerDecl)
    {
        // Check that the declaration is actually allowed to be nested inside container.
        if (!isDeclAllowed(
                parser->options.isInLanguageServer,
                containerDecl->astNodeType,
                decl->astNodeType))
        {
            StringBuilder sb;
            printDiagnosticArg(sb, decl->astNodeType);
            parser->sink->diagnose(
                Diagnostics::DeclNotAllowed{.declType = sb.produceString(), .location = decl->loc});
            decl->nestingAlreadyDiagnosed = true;
        }
        else
        {
            // For generic decls, we also need to check if the inner decl type is allowed to be
            // nested here.
            if (declToModify && declToModify != decl)
            {
                if (!isDeclAllowed(
                        parser->options.isInLanguageServer,
                        containerDecl->astNodeType,
                        declToModify->astNodeType))
                {
                    StringBuilder sb;
                    printDiagnosticArg(sb, declToModify->astNodeType);
                    parser->sink->diagnose(Diagnostics::DeclNotAllowed{
                        .declType = sb.produceString(),
                        .location = decl->loc});
                    declToModify->nestingAlreadyDiagnosed = true;
                }
            }
        }

        // If this is a namespace and already added, we don't want to add to the parent
        // Or add any modifiers
        if (as<NamespaceDecl>(decl) && decl->parentDecl)
        {
            return;
        }

        if (!as<GenericDecl>(containerDecl))
        {
            // Legacy HLSL code may treat a uniform parameter as a mutable temporary. We assign
            // the lexical parent so the helper can identify file and namespace parameters.
            decl->parentDecl = containerDecl;
            auto shadowVar = createUniformParameterShadowVarIfNeeded(parser, decl);

            // The helper has finished renaming the parameter and transferring `__transparent`.
            // We can now insert both declarations without exposing the parameter's members
            // through lookup. Generic declarations are handled by the separate case below.
            AddMember(containerDecl, decl);
            if (shadowVar)
                AddMember(containerDecl, shadowVar);

            // As a special case, if we are adding an unscoped enum to container, we should also
            // create static const decls for each enum case and add them to the container.
            if (auto enumDecl = isUnscopedEnum(decl))
            {
                for (auto enumCase : enumDecl->getMembersOfType<EnumCaseDecl>())
                {
                    // We add one alias per distinct case name. The redeclaration check of the
                    // `EnumCaseDecl` reports a repeated case, and an alias for it would be
                    // reported again at the same location.
                    if (enumDecl->getPrevDirectMemberDeclWithSameName(enumCase))
                        continue;
                    auto staticConstDecl = parser->astBuilder->create<LetDecl>();
                    staticConstDecl->nameAndLoc = enumCase->nameAndLoc;
                    addModifier(staticConstDecl, parser->astBuilder->create<HLSLStaticModifier>());
                    addModifier(staticConstDecl, parser->astBuilder->create<ConstModifier>());
                    auto aliasModifier =
                        parser->astBuilder->create<UnscopedEnumCaseAliasModifier>();
                    aliasModifier->enumCaseDecl = enumCase;
                    addModifier(staticConstDecl, aliasModifier);

                    // Copy visibility modifiers from the enum declaration
                    if (auto visibilityModifier = modifiers.findModifier<VisibilityModifier>())
                    {
                        auto newVisibilityModifier = as<VisibilityModifier>(
                            parser->astBuilder->createByNodeType(visibilityModifier->astNodeType));
                        addModifier(staticConstDecl, newVisibilityModifier);
                    }

                    auto valueExpr = parser->astBuilder->create<VarExpr>();
                    valueExpr->declRef = DeclRef<Decl>(enumCase);
                    staticConstDecl->initExpr = valueExpr;
                    staticConstDecl->loc = enumCase->loc;
                    AddMember(containerDecl, staticConstDecl);
                }
            }
        }
    }

    // Consider `for (int2 v = 0, w = int2(v.x < 2, 0); false;) {}`.
    // Parsing `w` can check `v.x` to distinguish comparison from generic application.
    // We attach the attribute before setting `ReadyForParserLookup` so that lookup can select
    // the new `v` over an earlier local with the same name.
    addHLSLForLoopInitializerAttributeIfNeeded(parser, decl);

    if (parser->semanticsVisitor && parser->getStage() == ParsingStage::Body)
    {
        // When we are in a deferred parsing stage for function bodies,
        // we will mark all local var decls as `ReadyForParserLookup` so they can
        // be returned via lookup.
        // Note that our lookup logic will ignore all unchecked decls, but during
        // parsing we don't want to ignore them, so we mark them as `ReadyForParserLookup`
        // here, which is a pseudo state that is only used during parsing.
        // Before checking the decl in semantic checking, we will mark them back as
        // `Unchecked`.
        decl->checkState = DeclCheckState::ReadyForParserLookup;
    }
}

static DeclBase* ParseDeclWithModifiers(
    Parser* parser,
    ContainerDecl* containerDecl,
    Modifiers modifiers,
    Scope* modifierScope)
{
    DeclBase* decl = nullptr;

    ScopedPendingModifiers modifierContext(parser, modifiers);

    auto loc = parser->tokenReader.peekLoc();
    switch (peekTokenType(parser))
    {
    case TokenType::Identifier:
        {
            // A declaration that starts with an identifier might be:
            //
            // - A keyword-based declaration (e.g., `cbuffer ...`)
            // - The beginning of a type in a declarator-based declaration (e.g., `int ...`)

            // First we will check whether we can use the identifier token
            // as a declaration keyword and parse a declaration using
            // its associated callback:
            Decl* parsedDecl = nullptr;
            if (tryParseUsingSyntaxDecl<Decl>(parser, &parsedDecl, LookupMask::Default))
            {
                decl = parsedDecl;
                break;
            }

            // This can also be a GLSL style buffer block declaration.
            if (parser->getSourceLanguage() == SourceLanguage::GLSL)
            {
                auto getLayoutArg = [&](const char* defaultLayout)
                {
                    if (auto dataLayoutMod = modifiers.findModifier<GLSLBufferDataLayoutModifier>())
                    {
                        if (as<GLSLStd140Modifier>(dataLayoutMod))
                            return "Std140DataLayout";
                        else if (as<GLSLStd430Modifier>(dataLayoutMod))
                            return "Std430DataLayout";
                        else if (as<GLSLScalarModifier>(dataLayoutMod))
                            return "ScalarDataLayout";
                    }
                    return defaultLayout;
                };
                if (AdvanceIf(parser, "buffer"))
                {
                    decl = as<Decl>(parseGLSLShaderStorageBufferDecl(
                        parser,
                        getLayoutArg("DefaultDataLayout")));
                    break;
                }
                else if (auto mod = findPotentialGLSLInterfaceBlockModifier(parser, modifiers))
                {
                    if (!parser->LookAheadToken(TokenType::LBrace, 1))
                    {
                        goto endOfGlslBufferBlock;
                    }

                    if (as<HLSLUniformModifier>(mod))
                    {
                        decl = as<Decl>(parseHLSLCBufferDeclWithLayout(
                            parser,
                            getLayoutArg("Std140DataLayout")));
                        break;
                    }
                    else
                    {
                        bool isGLSLBuiltinRedeclaration =
                            parser->tokenReader.peekToken().getLogicalSpelling().startsWith("gl_");
                        decl = ParseBufferBlockDecl(parser, "", nullptr);
                        if (isGLSLBuiltinRedeclaration)
                        {
                            // Ignore builtin redeclaration.
                            decl = parser->astBuilder->create<EmptyDecl>();
                            decl->loc = loc;
                        }
                        break;
                    }
                }
            endOfGlslBufferBlock:;
            }

            // Our final fallback case is to assume that the user is
            // probably writing a C-style declarator-based declaration.
            decl = ParseDeclaratorDecl(parser, containerDecl, modifiers);
            break;
        }
        break;

    // It is valid in HLSL/GLSL to have an "empty" declaration
    // that consists of just a semicolon. In particular, this
    // gets used a lot in GLSL to attach custom semantics to
    // shader input or output.
    //
    case TokenType::Semicolon:
        {
            advanceToken(parser);

            decl = parser->astBuilder->create<EmptyDecl>();
            decl->loc = loc;
        }
        break;

    case TokenType::LBrace:
    case TokenType::LParent:
        {
            // We shouldn't be seeing an LBrace or an LParent when expecting a decl.
            // However recovery logic may lead us here. In this case we just
            // skip the whole `{}` block and return an empty decl.
            if (!parser->isRecovering)
            {
                parser->sink->diagnose(Diagnostics::UnexpectedToken{
                    .tokenType = TokenTypeToString(parser->tokenReader.peekToken().getTypeTag()),
                    .location = loc});
            }
            SkipBalancedToken(&parser->tokenReader);
            decl = parser->astBuilder->create<EmptyDecl>();
            decl->loc = loc;
        }
        break;
    case TokenType::CompletionRequest:
        {
            if (modifiers.hasModifier<OverrideModifier>())
            {
                auto resultDecl = parser->astBuilder->create<EmptyDecl>();
                resultDecl->nameAndLoc = expectIdentifier(parser);
                decl = resultDecl;
            }
            else
            {
                decl = ParseDeclaratorDecl(parser, containerDecl, modifiers);
            }
        }
        break;
    // If nothing else matched, we try to parse an "ordinary" declarator-based declaration
    default:
        decl = ParseDeclaratorDecl(parser, containerDecl, modifiers);
        break;
    }

    // A `DeclGroup` comes from `ParseDeclaratorDecl`, which has already
    // completed its members.
    if (auto dd = as<Decl>(decl))
    {
        CompleteDecl(parser, dd, containerDecl, modifiers, modifierScope);
    }
    return decl;
}

static DeclBase* ParseDecl(Parser* parser, ContainerDecl* containerDecl)
{
    // If the decl to be parsed is a generic decl (e.g. a `func<T>(...)`), we need to
    // to make sure any exprs in the modifiers will have the correct scope so that the
    // generic parameters can be referenced.
    // However at this point, we don't even know if the decl is generic or not.
    // So we will create a temporary scope for the modifiers, and then hookup the temp
    // scope with the generic decl's scope once it is parsed.
    Scope* modifierScope = parser->astBuilder->create<Scope>();
    modifierScope->parent = parser->currentScope;
    ScopeDecl* scopeDecl = parser->astBuilder->create<ScopeDecl>();
    modifierScope->containerDecl = scopeDecl;
    scopeDecl->ownedScope = modifierScope;
    auto oldScope = parser->currentScope;
    parser->currentScope = modifierScope;
    Modifiers modifiers = ParseModifiers(parser);
    parser->currentScope = oldScope;
    return ParseDeclWithModifiers(parser, containerDecl, modifiers, modifierScope);
}

static Decl* ParseSingleDecl(Parser* parser, ContainerDecl* containerDecl)
{
    auto declBase = ParseDecl(parser, containerDecl);
    if (!declBase)
        return nullptr;
    if (auto decl = as<Decl>(declBase))
    {
        return decl;
    }
    else if (auto declGroup = as<DeclGroup>(declBase))
    {
        if (declGroup->decls.getCount() == 1)
        {
            return declGroup->decls[0];
        }
    }

    parser->sink->diagnose(Diagnostics::Unimplemented{
        .feature = "didn't expect multiple declarations here",
        .location = declBase->loc});
    return nullptr;
}

static bool parseGLSLGlobalDecl(Parser* parser, ContainerDecl* containerDecl)
{
    SLANG_UNUSED(containerDecl);

    if (AdvanceIf(parser, "precision"))
    {
        // skip global precision declarations.
        parser->ReadToken();
        parser->ReadToken();
        parser->ReadToken(TokenType::Semicolon);
        return true;
    }
    return false;
}

enum class InterfaceDefaultImplBodyStatus
{
    None,
    Complete,
    Partial,
};

// Storage declarations such as subscripts and properties represent default bodies on
// their accessors, so classify the whole accessor set before deciding how to handle it.
static InterfaceDefaultImplBodyStatus getStorageDeclDefaultImplBodyStatus(
    ContainerDecl* storageDecl,
    AccessorDecl** outFirstAccessorWithBody = nullptr)
{
    bool hasAccessorBody = false;
    bool hasAccessorWithoutBody = false;
    for (auto accessorDecl : storageDecl->getDirectMemberDeclsOfType<AccessorDecl>())
    {
        if (accessorDecl->body)
        {
            if (!hasAccessorBody && outFirstAccessorWithBody)
                *outFirstAccessorWithBody = accessorDecl;

            hasAccessorBody = true;
        }
        else
        {
            hasAccessorWithoutBody = true;
        }
    }

    if (hasAccessorBody && hasAccessorWithoutBody)
        return InterfaceDefaultImplBodyStatus::Partial;

    return hasAccessorBody ? InterfaceDefaultImplBodyStatus::Complete
                           : InterfaceDefaultImplBodyStatus::None;
}

static InterfaceDefaultImplBodyStatus getInterfaceDefaultImplBodyStatus(
    CallableDecl* callableDecl,
    AccessorDecl** outFirstAccessorWithBody = nullptr)
{
    if (auto funcDecl = as<FuncDecl>(callableDecl))
    {
        return funcDecl->body != nullptr ? InterfaceDefaultImplBodyStatus::Complete
                                         : InterfaceDefaultImplBodyStatus::None;
    }

    if (auto subscriptDecl = as<SubscriptDecl>(callableDecl))
    {
        // A subscript default implementation is represented by accessor bodies.
        return getStorageDeclDefaultImplBodyStatus(subscriptDecl, outFirstAccessorWithBody);
    }

    return InterfaceDefaultImplBodyStatus::None;
}

static void removeInterfaceDefaultImplBodyFromRequirement(Decl* parsedDecl)
{
    auto requirementDecl = maybeGetInner(parsedDecl);
    if (auto funcDecl = as<FuncDecl>(requirementDecl))
    {
        funcDecl->body = nullptr;
    }
    else if (auto subscriptDecl = as<SubscriptDecl>(requirementDecl))
    {
        // The parsed interface member remains the abstract requirement. Its accessor
        // bodies either belong to the duplicate `InterfaceDefaultImplDecl` or have
        // already been diagnosed as an unsupported partial default implementation.
        for (auto accessorDecl : subscriptDecl->getDirectMemberDeclsOfType<AccessorDecl>())
            accessorDecl->body = nullptr;
    }
}

static void parseInterfaceDefaultCallableAsExplicitGeneric(
    Parser* parser,
    Decl* parsedDecl,
    ContainerDecl* interfaceDecl)
{
    // If we parsed an interface callable with a body, parse it again as an
    // explicit generic decl on ThisType.
    auto astBuilder = parser->astBuilder;
    InterfaceDefaultImplDecl* genericDecl = astBuilder->create<InterfaceDefaultImplDecl>();
    parser->PushScope(genericDecl);

    // Create GenericTypeParamDecl for `This`.
    auto thisTypeDecl = astBuilder->create<GenericTypeParamDecl>();
    thisTypeDecl->nameAndLoc.name = getName(parser, "This");
    thisTypeDecl->parameterIndex = 0;
    genericDecl->thisTypeDecl = thisTypeDecl;
    AddMember(genericDecl, thisTypeDecl);

    // Create GenericTypeConstraintDecl for `This:IFoo`.
    auto thisTypeConstraint = astBuilder->create<GenericTypeConstraintDecl>();
    auto thisTypeVarExpr = astBuilder->create<VarExpr>();
    thisTypeVarExpr->name = getName(parser, "This");
    thisTypeVarExpr->scope = parser->currentScope;
    thisTypeConstraint->sub.exp = thisTypeVarExpr;

    // Since we can't form a DeclRef to the parent interface decl yet (because we are still parsing
    // it), we will use a `ThisInterfaceExpr` here to represent the interface type.
    auto thisInterfaceExpr = astBuilder->create<ThisInterfaceExpr>();
    thisInterfaceExpr->scope = parser->currentScope;
    thisTypeConstraint->sup.exp = thisInterfaceExpr;
    genericDecl->thisTypeConstraintDecl = thisTypeConstraint;
    AddMember(genericDecl, thisTypeConstraint);

    parser->FillPosition(genericDecl);
    parser->genericDepth++;
    auto newInnerDecl = as<Decl>(ParseDecl(parser, genericDecl));
    genericDecl->inner = newInnerDecl;
    newInnerDecl->parentDecl = genericDecl;
    parser->genericDepth--;
    parser->PopScope();
    AddMember(interfaceDecl, genericDecl);

    // Mark the requirement decl with `HasInterfaceDefaultImplModifier`.
    auto hasDefaultImplModifier = astBuilder->create<HasInterfaceDefaultImplModifier>();
    hasDefaultImplModifier->defaultImplDecl = genericDecl;
    addModifier(parsedDecl, hasDefaultImplModifier);

    // Update the name of the generic and newly parsed func, to ensure
    // the mangled name of the default impl func doesn't clash with the
    // requirement.
    StringBuilder sb;
    sb << getText(newInnerDecl->getName()) << "$defaultImpl";
    genericDecl->nameAndLoc.name = getName(parser, sb.produceString());

    newInnerDecl->nameAndLoc.name = genericDecl->getName();
    if (auto newInnerGenDecl = as<GenericDecl>(newInnerDecl))
    {
        // If the method itself is generic, continue to update the inner function's name.
        if (newInnerGenDecl->inner)
        {
            newInnerGenDecl->inner->nameAndLoc.name = genericDecl->getName();
        }
    }

    // Remove the body from the requirement decl.
    removeInterfaceDefaultImplBodyFromRequirement(parsedDecl);
}

static void maybeReparseInterfaceCallableAsExplicitGeneric(
    Parser* parser,
    Decl* parsedDecl,
    ContainerDecl* containerDecl,
    TokenReader tokenReader)
{
    auto callableDecl = as<CallableDecl>(maybeGetInner(parsedDecl));
    if (!callableDecl)
        return;

    AccessorDecl* accessorWithDefaultBody = nullptr;
    auto defaultImplBodyStatus =
        getInterfaceDefaultImplBodyStatus(callableDecl, &accessorWithDefaultBody);
    if (defaultImplBodyStatus == InterfaceDefaultImplBodyStatus::None)
        return;

    auto interfaceDecl = as<InterfaceDecl>(containerDecl);
    if (!interfaceDecl)
        return;

    if (defaultImplBodyStatus == InterfaceDefaultImplBodyStatus::Partial)
    {
        Decl* diagnosticDecl = accessorWithDefaultBody ? static_cast<Decl*>(accessorWithDefaultBody)
                                                       : static_cast<Decl*>(callableDecl);
        parser->sink->diagnose(
            Diagnostics::PartialInterfaceAccessorDefaultImplementation{.decl = diagnosticDecl});
        removeInterfaceDefaultImplBodyFromRequirement(parsedDecl);
        return;
    }

    if (parser->sink->getErrorCount() != 0)
        return;

    Parser newParser(*parser);
    newParser.tokenReader = tokenReader;
    parseInterfaceDefaultCallableAsExplicitGeneric(&newParser, parsedDecl, interfaceDecl);
}

static void parseDecls(Parser* parser, ContainerDecl* containerDecl, MatchedTokenType matchType)
{
    TokenReader tokenReader;
    Token closingBraceToken;
    bool parentIsInterface = containerDecl->astNodeType == ASTNodeType::InterfaceDecl;
    while (!AdvanceIfMatch(parser, matchType, &closingBraceToken))
    {
        if (parser->getSourceLanguage() == SourceLanguage::GLSL)
        {
            if (parseGLSLGlobalDecl(parser, containerDecl))
                continue;
        }
        if (parentIsInterface)
            tokenReader = parser->tokenReader;
        auto decl = ParseDecl(parser, containerDecl);
        if (parentIsInterface)
        {
            // If we parsed an interface method with a body (for the default implementation),
            // we will create a duplicate decl where it is nested inside an explicit generic
            // decl, such that `ThisType` is a generic type parameter.
            // For an example, if the user writes:
            // ```
            // interface IFoo {
            //  int getVal();
            //  int getGreaterVal() { return getVal() + 1; }
            // }
            // ```
            // We will represent `IFoo` as:
            // ```
            // interface IFoo {
            //     int getVal();
            //
            //     [HasInterfaceDefaultImplModifier(getGreaterVal_defaultImpl)]
            //     int getGreaterVal();
            //
            //     __interface_default_impl_generic<This:IFoo>
            //     int getGreaterVal_defaultImpl() {
            //        // `this` here will have type `This` (generic param).
            //        return this.getVal() + 1;
            //     }
            // }
            // ```
            // Where `__interface_default_impl_generic` is a sub-class of `__generic`, and
            // acts exactly like a generic. The sub-class is just to make it easy to
            // identify a default impl. An interface default impl decl will not be treated
            // as an interface requirement and lowered as an entry in the witness table,
            // instead it is just an ordinary member decl that will be lowered into an
            // `IRGeneric`.
            //
            // Ideally we would achieve the same result by parsing the function once, and
            // then clone the AST nodes to represent `getGreaterVal_defaultImpl`, but we
            // don't have the infrastructure to do that just yet. So we will play a dirty
            // trick to achieve the same effect by re-parsing the method body as an
            // explicit generic decl. Fortunately, this redundant parsing won't actually
            // cause too much redundant work, because the function bodies are only parsed
            // as an `UnparsedStmt` at this stage of parsing, which is a relatively simple
            // process. Once we have the functionality to systematically clone AST nodes,
            // we can eliminate this reparsing hack.
            maybeReparseInterfaceCallableAsExplicitGeneric(
                parser,
                as<Decl>(decl),
                containerDecl,
                tokenReader);
        }
    }
    containerDecl->closingSourceLoc = closingBraceToken.getLoc();
}

static void parseDeclBody(Parser* parser, ContainerDecl* parent)
{
    parser->PushScope(parent);

    parser->ReadToken(TokenType::LBrace);
    parseDecls(parser, parent, MatchedTokenType::CurlyBraces);

    parser->PopScope();
}


void Parser::parseSourceFile(ContainerDecl* program)
{
    SLANG_AST_BUILDER_RAII(astBuilder);

    if (outerScope)
    {
        currentScope = outerScope;
    }

    currentModule = getModuleDecl(program);

    // Verify that the language version is valid.
    if (getSourceLanguage() == SourceLanguage::Slang)
    {
        if (!isValidSlangLanguageVersion(currentModule->languageVersion))
        {
            sink->diagnose(Diagnostics::UnknownLanguageVersion{
                .version = String(currentModule->languageVersion),
                .location = program->loc});
        }
    }

    // If the program already has a scope, then
    // reuse it instead of overwriting it!
    if (program->ownedScope)
        PushScope(program->ownedScope);
    else
        PushScope(program);

    // A single `ModuleDecl` might span multiple source files, so it
    // is possible that we are parsing a new source file into a module
    // that has already been created and filled in for a previous
    // source file.
    //
    // If this is the first source file for the module then we expect
    // its location information to be invalid, and we will set it to
    // refer to the start of the first source file.
    //
    // This convention is reasonable for any single-source-file module,
    // and about as good as possible for multiple-file modules.
    //
    if (!program->loc.isValid())
    {
        program->loc = tokenReader.peekLoc();
    }

    if (getSourceLanguage() == SourceLanguage::GLSL)
    {
        auto glslName = getName(this, "glsl");
        if (program->nameAndLoc.name != glslName)
        {
            auto importDecl = astBuilder->create<ImportDecl>();
            importDecl->moduleNameAndLoc.name = glslName;
            importDecl->scope = currentScope;
            AddMember(currentScope, importDecl);
        }
    }

    parseDecls(this, program, MatchedTokenType::File);
    PopScope();

    SLANG_RELEASE_ASSERT(currentScope == outerScope);
    currentScope = nullptr;
}

Decl* Parser::ParseStruct()
{
    return this->ParseStruct(astBuilder->create<StructDecl>());
}

Decl* Parser::ParseStruct(StructDecl* decl)
{
    ReadToken(as<HLSLClassDecl>(decl) ? "class" : "struct");
    FillPosition(decl);

    if (LookAheadToken(TokenType::LBracket))
    {
        if (currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2026)
        {
            sink->diagnose(
                Diagnostics::InvalidBracketAttributesPlacement{.location = tokenReader.peekLoc()});
        }
        else if (currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2025)
        {
            sink->diagnose(Diagnostics::DeprecatedBracketAttributesPlacement{
                .location = tokenReader.peekLoc()});
        }
        // note: no diagnostics before Slang version 2025

        Modifier** modifierLink = &decl->modifiers.first;

        // Even if this syntax is now removed in Slang 2026, we'll still parse
        // it to keep the diagnostics output sane.
        ParseSquareBracketAttributes(this, &modifierLink);
    }

    // Skip completion request token to prevent producing a type named completion request.
    AdvanceIf(this, TokenType::CompletionRequest);

    if (LookAheadToken(TokenType::Identifier))
    {
        decl->nameAndLoc = expectIdentifier(this);
    }
    else
    {
        decl->nameAndLoc.name = generateName(this);
        decl->nameAndLoc.loc = decl->loc;
    }
    return parseOptGenericDecl(
        this,
        [&](GenericDecl* genericParent)
        {
            // We allow for an inheritance clause on a `struct`
            // so that it can conform to interfaces.
            parseOptionalInheritanceClause(this, decl);
            if (AdvanceIf(this, TokenType::OpAssign))
            {
                decl->aliasedType = ParseTypeExp();
                PushScope(decl);
                PopScope();
                if (!LookAheadToken(TokenType::Semicolon))
                {
                    this->diagnose(Diagnostics::UnexpectedTokenExpectedTokenType{
                        .actualToken =
                            TokenTypeToString(this->tokenReader.peekToken().getTypeTag()),
                        .expectedToken = "';'",
                        .location = this->tokenReader.peekToken().getLoc()});
                }
                return decl;
            }
            if (LookAheadToken(TokenType::Semicolon))
            {
                decl->hasBody = false;
                return decl;
            }
            maybeParseGenericConstraints(this, genericParent);
            parseDeclBody(this, decl);
            return decl;
        });
}

Decl* Parser::ParseClass()
{
    ClassDecl* rs = astBuilder->create<ClassDecl>();
    ReadToken("class");

    AdvanceIf(this, TokenType::CompletionRequest);

    FillPosition(rs);
    rs->nameAndLoc = expectIdentifier(this);

    return parseOptGenericDecl(
        this,
        [&](GenericDecl* genericParent)
        {
            parseOptionalInheritanceClause(this, rs);
            maybeParseGenericConstraints(this, genericParent);
            parseDeclBody(this, rs);
            return rs;
        });
}

Decl* Parser::ParseGLSLInterfaceBlock()
{
    //
    // MyBlockName { float myData[]; } myBufferName;
    //
    // This returns a struct decl representing the fields

    auto* rs = astBuilder->create<GLSLInterfaceBlockDecl>();
    FillPosition(rs);

    // As for struct, skip completion request token to prevent producing a
    // block named completion request.
    AdvanceIf(this, TokenType::CompletionRequest);
    rs->nameAndLoc = expectIdentifier(this);
    parseDeclBody(this, rs);
    return rs;
}

static EnumCaseDecl* parseEnumCaseDecl(Parser* parser)
{
    EnumCaseDecl* decl = parser->astBuilder->create<EnumCaseDecl>();
    parser->FillPosition(decl);

    decl->nameAndLoc = expectIdentifier(parser);

    if (AdvanceIf(parser, TokenType::OpAssign))
    {
        decl->tagExpr = parser->ParseArgExpr();
    }

    return decl;
}

static Decl* parseEnumDecl(Parser* parser)
{
    EnumDecl* decl = parser->astBuilder->create<EnumDecl>();
    parser->ReadToken("enum");

    // HACK: allow the user to write `enum class` in case
    // they are trying to share a header between C++ and Slang.
    //
    // TODO: diagnose this with a warning some day, and move
    // toward deprecating it.
    //
    Token classToken{};
    bool isEnumClass = AdvanceIf(parser, "class", &classToken);
    bool isUnscoped = false;

    if (!isEnumClass)
    {
        if (parser->options.optionSet.getBoolOption(CompilerOptionName::UnscopedEnum))
        {
            isUnscoped = true;
        }
    }

    AdvanceIf(parser, TokenType::CompletionRequest);

    parser->FillPosition(decl);

    if (parser->tokenReader.peekTokenType() != TokenType::Identifier)
    {
        decl->nameAndLoc.name = generateName(parser);
        decl->nameAndLoc.loc = decl->loc;

        if (!isEnumClass)
        {
            isUnscoped = true;
        }
        else
        {
            // enum class cannot be anonymous
            parser->sink->diagnose(
                Diagnostics::AnonymousScopedEnum{.classLocation = classToken.getLoc()});
        }
    }
    else
    {
        decl->nameAndLoc = expectIdentifier(parser);
    }


    return parseOptGenericDecl(
        parser,
        [&](GenericDecl* genericParent)
        {
            // If the type needs to be unscoped, insert modifiers to make it so.
            if (isUnscoped && !genericParent)
            {
                addModifier(decl, parser->astBuilder->create<UnscopedEnumAttribute>());
            }

            // If the enum was declared as an enum class, insert a modifier for
            // conflicting unscoped/scoped enum detection.
            if (isEnumClass)
            {
                auto enumClassModifier = parser->astBuilder->create<EnumClassModifier>();
                enumClassModifier->loc = classToken.getLoc();
                enumClassModifier->keywordName = getName(parser, classToken.getLogicalSpelling());
                addModifier(decl, enumClassModifier);
            }

            parseOptionalInheritanceClause(parser, decl);
            maybeParseGenericConstraints(parser, genericParent);
            parser->ReadToken(TokenType::LBrace);
            Token closingToken;
            parser->pushScopeAndSetParent(decl);
            while (!AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces, &closingToken))
            {
                EnumCaseDecl* caseDecl = parseEnumCaseDecl(parser);
                AddMember(decl, caseDecl);

                if (AdvanceIf(parser, TokenType::RBrace))
                    break;

                parser->ReadToken(TokenType::Comma);
            }
            parser->PopScope();
            decl->closingSourceLoc = closingToken.getLoc();
            return decl;
        });
}

static Stmt* ParseSwitchStmt(Parser* parser)
{
    SwitchStmt* stmt = parser->astBuilder->create<SwitchStmt>();
    parser->FillPosition(stmt);
    parser->ReadToken("switch");
    parser->ReadToken(TokenType::LParent);
    stmt->condition = parser->ParseExpression();
    parser->ReadToken(TokenType::RParent);
    stmt->body = parser->parseBlockStatement(AllowCaseDefaultStatements::Allow);
    return stmt;
}

static Stmt* ParseCaseStmt(Parser* parser)
{
    CaseStmt* stmt = parser->astBuilder->create<CaseStmt>();
    parser->FillPosition(stmt);
    parser->ReadToken("case");
    stmt->expr = parser->ParseExpression();
    parser->ReadToken(TokenType::Colon);
    return stmt;
}

static Stmt* ParseDefaultStmt(Parser* parser)
{
    DefaultStmt* stmt = parser->astBuilder->create<DefaultStmt>();
    parser->FillPosition(stmt);
    parser->ReadToken("default");
    parser->ReadToken(TokenType::Colon);
    return stmt;
}

static Stmt* parseTargetSwitchStmtImpl(Parser* parser, TargetSwitchStmt* stmt)
{
    parser->FillPosition(stmt);
    parser->ReadToken();
    if (!beginMatch(parser, MatchedTokenType::CurlyBraces))
    {
        return stmt;
    }
    Token closingBraceToken;
    while (!AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces, &closingBraceToken))
    {
        ScopeDecl* scopeDecl = parser->astBuilder->create<ScopeDecl>();
        parser->pushScopeAndSetParent(scopeDecl);
        List<Token> caseNames;
        for (;;)
        {
            if (parser->LookAheadToken("case"))
            {
                parser->ReadToken();
                caseNames.add(parser->ReadToken());
                parser->ReadToken(TokenType::Colon);
            }
            else if (parser->LookAheadToken("default"))
            {
                auto token = parser->ReadToken();
                parser->ReadToken(TokenType::Colon);
                // We keep the default label's location and give its capability token
                // an empty spelling because this case names no capability.
                caseNames.add(parser->astBuilder->getTokenPool()->createToken(
                    token.getTypeTag(),
                    UnownedStringSlice(),
                    token.getLoc(),
                    token.getFlags()));
            }
            else
                break;
        }
        if (caseNames.getCount() == 0)
        {
            parser->sink->diagnose(Diagnostics::UnexpectedTokenExpectedTokenType{
                .actualToken = TokenTypeToString(parser->tokenReader.peekToken().getTypeTag()),
                .expectedToken = "'case' or 'default'",
                .location = parser->tokenReader.peekLoc()});
            parser->isRecovering = true;
            goto recover;
        }
        else
        {
            Stmt* bodyStmt = nullptr;
            for (;;)
            {
                if (parser->LookAheadToken("case") || parser->LookAheadToken("default") ||
                    parser->LookAheadToken(TokenType::RBrace) ||
                    parser->LookAheadToken(TokenType::EndOfFile))
                    break;
                auto nextStmt = parser->ParseStatement(stmt);
                if (nextStmt)
                {
                    if (!bodyStmt)
                    {
                        bodyStmt = nextStmt;
                    }
                    else if (auto seqStmt = as<SeqStmt>(bodyStmt))
                    {
                        seqStmt->stmts.add(nextStmt);
                    }
                    else
                    {
                        SeqStmt* newBody = parser->astBuilder->create<SeqStmt>();
                        newBody->loc = bodyStmt->loc;
                        newBody->stmts.add(bodyStmt);
                        newBody->stmts.add(nextStmt);
                        bodyStmt = newBody;
                    }
                }
            }

            for (auto caseName : caseNames)
            {
                TargetCaseStmt* targetCase = parser->astBuilder->create<TargetCaseStmt>();
                auto cap = findCapabilityName(caseName.getLogicalSpelling());
                if (caseName.getLogicalSpelling().getLength() && cap == CapabilityName::Invalid)
                {
                    parser->sink->diagnose(Diagnostics::UnknownTargetName{
                        .name = caseName.getLogicalSpelling(),
                        .location = caseName.getLoc()});
                }
                targetCase->capability = (int32_t)cap;
                targetCase->capabilityToken = caseName;
                targetCase->loc = caseName.getLoc();
                targetCase->body = bodyStmt;
                stmt->targetCases.add(targetCase);
            }
        }
    recover:;
        TryRecover(parser);
        parser->PopScope();
    }
    return stmt;
}

static Stmt* parseTargetSwitchStmt(Parser* parser)
{
    auto stmt = parser->astBuilder->create<TargetSwitchStmt>();
    return parseTargetSwitchStmtImpl(parser, stmt);
}

static Stmt* parseStageSwitchStmt(Parser* parser)
{
    auto stmt = parser->astBuilder->create<StageSwitchStmt>();
    return parseTargetSwitchStmtImpl(parser, stmt);
}

static Stmt* parseIntrinsicAsmStmt(Parser* parser)
{
    IntrinsicAsmStmt* stmt = parser->astBuilder->create<IntrinsicAsmStmt>();
    parser->FillPosition(stmt);
    parser->ReadToken();

    stmt->asmText =
        getStringLiteralTokenValue(parser->ReadToken(TokenType::StringLiteral), parser->sink);

    while (AdvanceIf(parser, TokenType::Comma))
    {
        stmt->args.add(parser->ParseArgExpr());
    }

    parser->ReadToken(TokenType::Semicolon);
    return stmt;
}

GpuForeachStmt* ParseGpuForeachStmt(Parser* parser)
{
    // Hard-coding parsing of the following:
    // __GPU_FOREACH(renderer, gridDims, LAMBDA(uint3 dispatchThreadID) {
    //  kernelCall(args, ...); });

    // Setup the scope so that dispatchThreadID is in scope for kernelCall
    ScopeDecl* scopeDecl = parser->astBuilder->create<ScopeDecl>();
    GpuForeachStmt* stmt = parser->astBuilder->create<GpuForeachStmt>();
    stmt->scopeDecl = scopeDecl;

    parser->FillPosition(stmt);
    parser->ReadToken("__GPU_FOREACH");
    parser->ReadToken(TokenType::LParent);
    stmt->device = parser->ParseArgExpr();
    parser->ReadToken(TokenType::Comma);
    stmt->gridDims = parser->ParseArgExpr();

    parser->ReadToken(TokenType::Comma);
    parser->ReadToken("LAMBDA");
    parser->ReadToken(TokenType::LParent);

    auto idType = parser->ParseTypeExp();
    NameLoc varNameAndLoc = expectIdentifier(parser);
    VarDecl* varDecl = parser->astBuilder->create<VarDecl>();
    varDecl->nameAndLoc = varNameAndLoc;
    varDecl->loc = varNameAndLoc.loc;
    varDecl->type = idType;
    stmt->dispatchThreadID = varDecl;

    parser->ReadToken(TokenType::RParent);
    parser->ReadToken(TokenType::LBrace);

    parser->pushScopeAndSetParent(scopeDecl);
    AddMember(parser->currentScope, varDecl);

    stmt->kernelCall = parser->ParseExpression();

    parser->PopScope();

    parser->ReadToken(TokenType::Semicolon);
    parser->ReadToken(TokenType::RBrace);

    parser->ReadToken(TokenType::RParent);

    parser->ReadToken(TokenType::Semicolon);

    return stmt;
}

static bool _isType(Decl* decl)
{
    return decl && (as<AggTypeDecl>(decl) || as<SimpleTypeDecl>(decl));
}

// TODO(JS):
// This only handles StaticMemberExpr, and VarExpr lookup scenarios!
static Decl* _tryResolveDecl(Parser* parser, Expr* expr)
{
    if (auto staticMemberExpr = as<StaticMemberExpr>(expr))
    {
        Decl* baseTypeDecl = _tryResolveDecl(parser, staticMemberExpr->baseExpression);
        if (!baseTypeDecl)
        {
            return nullptr;
        }
        if (AggTypeDecl* aggTypeDecl = as<AggTypeDecl>(baseTypeDecl))
        {
            // TODO(JS):
            // Is it valid to always have empty substitution set here?
            DeclRef<ContainerDecl> declRef(aggTypeDecl);

            auto lookupResult = lookUpDirectAndTransparentMembers(
                parser->astBuilder,
                parser->semanticsVisitor,
                staticMemberExpr->name,
                aggTypeDecl,
                declRef);

            if (!lookupResult.isValid() || lookupResult.isOverloaded())
                return nullptr;

            return lookupResult.item.declRef.getDecl();
        }

        // Didn't find it
        return nullptr;
    }

    if (auto varExpr = as<VarExpr>(expr))
    {
        // Do the lookup in the current scope
        auto lookupResult = lookUp(
            parser->astBuilder,
            parser->semanticsVisitor,
            varExpr->name,
            parser->currentScope);
        if (!lookupResult.isValid() || lookupResult.isOverloaded())
            return nullptr;

        return lookupResult.item.declRef.getDecl();
    }

    return nullptr;
}

static bool isTypeName(Parser* parser, Name* name)
{
    auto lookupResult =
        lookUp(parser->astBuilder, parser->semanticsVisitor, name, parser->currentScope);
    if (!lookupResult.isValid() || lookupResult.isOverloaded())
        return false;

    return _isType(lookupResult.item.declRef.getDecl());
}

static bool peekTypeName(Parser* parser)
{
    if (!parser->LookAheadToken(TokenType::Identifier))
        return false;

    auto name = parser->tokenReader.peekToken().getName();
    return isTypeName(parser, name);
}

/// Return true if the statement at the next token is a `new` expression, such as
/// `new Guard(1).run();`, and not a declaration whose type is named `new`, such as `new x;`.
static bool peekNewExprStmt(Parser* parser)
{
    if (!parser->LookAheadToken("new") || !parser->LookAheadToken(TokenType::Identifier, 1))
        return false;

    // Because `new` is a contextual keyword, we tell the two forms apart by the token after
    // the identifier. The callee of a `new` expression continues with `(`, `<`, `.` or `::`,
    // and none of them can follow the name that a statement declares: `(` and `<` after a
    // name declare a function, which a statement cannot do. `new Empty;` remains a
    // declaration, because only the meaning of `new` could tell it from `new x;`.
    return parser->LookAheadToken(TokenType::LParent, 2) ||
           parser->LookAheadToken(TokenType::OpLess, 2) ||
           parser->LookAheadToken(TokenType::Dot, 2) || parser->LookAheadToken(TokenType::Scope, 2);
}

Stmt* parseCompileTimeForStmt(Parser* parser)
{
    ScopeDecl* scopeDecl = parser->astBuilder->create<ScopeDecl>();
    CompileTimeForStmt* stmt = parser->astBuilder->create<CompileTimeForStmt>();
    stmt->scopeDecl = scopeDecl;

    Token forTok = parser->ReadToken("for");

    if (parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_202C)
    {
        // $for has been removed in Slang 202c
        parser->sink->diagnose(Diagnostics::CompileTimeForIsRemoved{.location = forTok.getLoc()});
    }
    else if (parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2025)
    {
        // we'll warn about the deprecation of $for in Slang 2025 and 2026
        parser->sink->diagnose(
            Diagnostics::CompileTimeForIsDeprecated{.location = forTok.getLoc()});
    }

    parser->ReadToken(TokenType::LParent);

    NameLoc varNameAndLoc = expectIdentifier(parser);
    VarDecl* varDecl = parser->astBuilder->create<VarDecl>();
    varDecl->nameAndLoc = varNameAndLoc;
    varDecl->loc = varNameAndLoc.loc;
    varDecl->checkState = DeclCheckState::ReadyForParserLookup;

    stmt->varDecl = varDecl;

    parser->ReadToken("in");
    parser->ReadToken("Range");
    parser->ReadToken(TokenType::LParent);

    Expr* rangeBeginExpr = nullptr;
    Expr* rangeEndExpr = parser->ParseArgExpr();
    if (AdvanceIf(parser, TokenType::Comma))
    {
        rangeBeginExpr = rangeEndExpr;
        rangeEndExpr = parser->ParseArgExpr();
    }

    stmt->rangeBeginExpr = rangeBeginExpr;
    stmt->rangeEndExpr = rangeEndExpr;

    parser->ReadToken(TokenType::RParent);
    parser->ReadToken(TokenType::RParent);

    parser->pushScopeAndSetParent(scopeDecl);
    AddMember(parser->currentScope, varDecl);

    stmt->body = parser->parseControlFlowBody();

    parser->PopScope();

    return stmt;
}

Stmt* parseCompileTimeStmt(Parser* parser)
{
    parser->ReadToken(TokenType::Dollar);
    if (parser->LookAheadToken("for"))
    {
        return parseCompileTimeForStmt(parser);
    }
    else
    {
        Unexpected(parser);
        return nullptr;
    }
}

Stmt* Parser::ParseStatement(Stmt* parentStmt, AllowCaseDefaultStatements allowCaseDefault)
{
    auto modifiers = ParseModifiers(this);

    Stmt* statement = nullptr;
    if (LookAheadToken(TokenType::LBrace))
        statement = parseBlockStatement();
    else if (LookAheadToken("if"))
    {
        if (LookAheadToken("let", 2))
        {
            statement = parseIfLetStatement();
        }
        else
        {
            statement = parseIfStatement();
        }
    }
    else if (LookAheadToken("for"))
        statement = ParseForStatement();
    else if (LookAheadToken("while"))
        statement = ParseWhileStatement();
    else if (LookAheadToken("do"))
        statement = ParseDoStatement();
    else if (LookAheadToken("break"))
        statement = ParseBreakStatement();
    else if (LookAheadToken("continue"))
        statement = ParseContinueStatement();
    else if (LookAheadToken("return"))
        statement = ParseReturnStatement();
    else if (LookAheadToken("discard"))
    {
        statement = astBuilder->create<DiscardStmt>();
        FillPosition(statement);
        ReadToken("discard");
        ReadToken(TokenType::Semicolon);
    }
    else if (LookAheadToken("switch"))
        statement = ParseSwitchStmt(this);
    else if (LookAheadToken("__target_switch"))
        statement = parseTargetSwitchStmt(this);
    else if (LookAheadToken("__stage_switch"))
        statement = parseStageSwitchStmt(this);
    else if (LookAheadToken("__intrinsic_asm"))
        statement = parseIntrinsicAsmStmt(this);
    else if (LookAheadToken("case"))
    {
        statement = ParseCaseStmt(this); // should always return non-null
        SLANG_RELEASE_ASSERT(statement); // ... so we'll assert that it's the case
        if (allowCaseDefault != AllowCaseDefaultStatements::Allow)
            sink->diagnose(Diagnostics::CaseOutsideSwitch{.stmt = statement});
    }
    else if (LookAheadToken("default"))
    {
        statement = ParseDefaultStmt(this); // should always return non-null
        SLANG_RELEASE_ASSERT(statement);    // ... so we'll assert that it's the case
        if (allowCaseDefault != AllowCaseDefaultStatements::Allow)
            sink->diagnose(Diagnostics::DefaultOutsideSwitch{.stmt = statement});
    }
    else if (LookAheadToken("__GPU_FOREACH"))
        statement = ParseGpuForeachStmt(this);
    else if (LookAheadToken(TokenType::Dollar))
    {
        statement = parseCompileTimeStmt(this);
    }
    else if (LookAheadToken("defer"))
    {
        statement = ParseDeferStatement();
    }
    else if (LookAheadToken("try") || peekNewExprStmt(this))
    {
        statement = ParseExpressionStatement();
    }
    else if (LookAheadToken("throw"))
    {
        statement = ParseThrowStatement();
    }
    else if (LookAheadToken("__requireCapability"))
    {
        statement = ParseRequireCapabilityStatement();
    }
    else if (LookAheadToken(TokenType::Identifier) || LookAheadToken(TokenType::Scope))
    {
        if (LookAheadToken(TokenType::Identifier) && LookAheadToken(TokenType::Colon, 1))
        {
            // An identifier followed by an ":" is a label.
            return parseLabelStatement();
        }

        // We might be looking at a local declaration, or an
        // expression statement, and we need to figure out which.
        //
        // We'll solve this with backtracking for now.
        //
        // TODO: This should not require backtracking at all.

        TokenReader::ParsingCursor startPos = tokenReader.getCursor();

        // Try to parse a type (knowing that the type grammar is
        // a subset of the expression grammar, and so this should
        // always succeed).
        //
        // HACK: The type grammar that `ParseType` supports is *not*
        // a subset of the expression grammar because it includes
        // type specififers like `struct` and `enum` declarations
        // which should always be the start of a declaration.
        //
        // TODO: Before launching into this attempt to parse a type,
        // this logic should really be looking up the `SyntaxDecl`,
        // if any, assocaited with the identifier. If a piece of
        // syntax is discovered, then it should dictate the next
        // steps of parsing, and only in the case where the lookahead
        // isn't a keyword should we fall back to the approach
        // here.
        //
        bool prevHasSeenCompletionToken = hasSeenCompletionToken;
        Expr* type = ParseType();

        // We don't actually care about the type, though, so
        // don't retain it
        //
        // TODO: There is no reason to throw away the work we
        // did parsing the `type` expression. Once we disambiguate
        // what to do, we should be able to use the expression
        // we already parsed as a starting point for whatever we
        // parse next. E.g., if we have `A.b` and the lookahead is `+`
        // then we can use `A.b` as the left-hand-side expression
        // when starting to parse an infix expression.
        //
        type = nullptr;
        SLANG_UNUSED(type);

        // TODO: If we decide to intermix parsing of statement bodies
        // with semantic checking (by delaying the parsing of bodies
        // until semantic context is available), then we could look
        // at the *type* of `type` to disambiguate what to do next,
        // which might result in a nice simplification (at the cost
        // of definitely making the grammar context-dependent).

        // If the next token after we parsed a type looks like
        // we are going to declare a variable, then lets guess
        // that this is a declaration.
        //
        // TODO(tfoley): this wouldn't be robust for more
        // general kinds of declarators (notably pointer declarators),
        // so we'll need to be careful about this.
        //
        // If the line being parsed token is `Something* ...`, then the `*`
        // is already consumed by `ParseType` above and the current logic
        // will continue to parse as var declaration instead of a mul expr.
        // In this context it makes sense to disambiguate
        // in favor of a pointer over a multiply, since a multiply
        // expression can't appear at the start of a statement
        // with any side effects.
        //
        //
        if (!hasSeenCompletionToken &&
            (LookAheadToken(TokenType::Identifier) || LookAheadToken(TokenType::CompletionRequest)))
        {
            // Reset the cursor and try to parse a declaration now.
            // Note: the declaration will consume any modifiers
            // that had been in place on the statement.
            tokenReader.setCursor(startPos);
            statement = parseVarDeclrStatement(modifiers);
            return statement;
        }

        // Fallback: reset and parse an expression
        hasSeenCompletionToken = prevHasSeenCompletionToken;
        tokenReader.setCursor(startPos);
        statement = ParseExpressionStatement();
    }
    else if (LookAheadToken(TokenType::Semicolon))
    {
        if (as<IfStmt>(parentStmt))
        {
            // An empty statement after an `if` is probably a mistake,
            // so we will diagnose it as such.
            //
            sink->diagnose(
                Diagnostics::UnintendedEmptyStatement{.location = tokenReader.peekLoc()});
        }
        statement = astBuilder->create<EmptyStmt>();
        FillPosition(statement);
        ReadToken(TokenType::Semicolon);
    }
    else
    {
        // Default case should always fall back to parsing an expression,
        // and then let that detect any errors
        statement = ParseExpressionStatement();
    }

    if (statement && !as<DeclStmt>(statement))
    {
        // Install any modifiers onto the statement.
        // Note: this path is bypassed in the case of a
        // declaration statement, so we don't end up
        // doubling up the modifiers.
        statement->modifiers = modifiers;
    }

    return statement;
}

// Look ahead token, skipping all modifiers.
bool lookAheadTokenAfterModifiers(Parser* parser, const char* token)
{
    TokenReader tokenPreview = parser->tokenReader;
    for (;;)
    {
        if (tokenPreview.peekToken().getLogicalSpelling() == token)
            return true;
        else if (auto syntaxDecl = tryLookUpSyntaxDecl(parser, tokenPreview.peekToken().getName()))
        {
            if (syntaxDecl->syntaxClass.isSubClassOf<Modifier>())
            {
                tokenPreview.advanceToken();
                continue;
            }
        }
        break;
    }
    return false;
}

bool Parser::isLookaheadADeclKeywordAllowedInStmtContexts()
{
    // HACK: `parseBlockStatement` routes only selected declaration keywords through
    // `ParseDecl`. For example, HLSL `class Local { int x; };` needs that route rather
    // than expression parsing. This allow-list mixes parsing with placement rules.
    // TODO (#13499): We should register `struct` and `class` as `SyntaxDecl`s in the language
    // scope. After modifiers, block parsing should look up an identifier and use
    // `ParseDecl` when its syntax declaration represents a declaration AST node.
    // Semantic checking should then enforce which declarations are allowed in blocks.
    if (lookAheadTokenAfterModifiers(this, "struct"))
        return true;
    if (getSourceLanguage() != SourceLanguage::HLSL)
        return false;
    return lookAheadTokenAfterModifiers(this, "class");
}

Stmt* Parser::parseBlockStatement(AllowCaseDefaultStatements allowCaseDefault)
{
    if (!beginMatch(this, MatchedTokenType::CurlyBraces))
    {
        auto emptyStmt = astBuilder->create<EmptyStmt>();
        FillPosition(emptyStmt);
        return emptyStmt;
    }

    ScopeDecl* scopeDecl = astBuilder->create<ScopeDecl>();
    BlockStmt* blockStatement = astBuilder->create<BlockStmt>();
    blockStatement->scopeDecl = scopeDecl;
    pushScopeAndSetParent(scopeDecl);

    Stmt* body = nullptr;

    if (!tokenReader.isAtEnd())
    {
        FillPosition(blockStatement);
    }

    Token closingBraceToken;
    auto addStmt = [&](Stmt* stmt)
    {
        if (!body)
        {
            body = stmt;
        }
        else if (auto seqStmt = as<SeqStmt>(body))
        {
            seqStmt->stmts.add(stmt);
        }
        else
        {
            SeqStmt* newBody = astBuilder->create<SeqStmt>();
            newBody->loc = blockStatement->loc;
            newBody->stmts.add(body);
            newBody->stmts.add(stmt);

            body = newBody;
        }
    };
    while (!AdvanceIfMatch(this, MatchedTokenType::CurlyBraces, &closingBraceToken))
    {
        if (isLookaheadADeclKeywordAllowedInStmtContexts())
        {
            auto declBase = ParseDecl(this, scopeDecl);
            if (auto declGroup = as<DeclGroup>(declBase))
            {
                for (auto subDecl : declGroup->decls)
                {
                    if (auto varDecl = as<VarDeclBase>(subDecl))
                    {
                        auto declStmt = astBuilder->create<DeclStmt>();
                        declStmt->loc = varDecl->loc;
                        declStmt->decl = varDecl;
                        addStmt(declStmt);
                    }
                }
            }
            continue;
        }
        else if (AdvanceIf(this, "typedef"))
        {
            auto typeDefDecl = parseTypeDef(this, nullptr);
            AddMember(scopeDecl, (Decl*)typeDefDecl);
            continue;
        }
        else if (AdvanceIf(this, "typealias"))
        {
            auto typeDefDecl = parseTypeAliasDecl(this, nullptr);
            AddMember(scopeDecl, (Decl*)typeDefDecl);
            continue;
        }

        auto stmt = ParseStatement(nullptr, allowCaseDefault);

        if (stmt)
            addStmt(stmt);

        TryRecover(this);
    }
    PopScope();

    // Save the closing braces source loc
    blockStatement->closingSourceLoc = closingBraceToken.getLoc();

    if (!body)
    {
        body = astBuilder->create<EmptyStmt>();
        body->loc = blockStatement->loc;
    }

    blockStatement->body = body;
    return blockStatement;
}

Stmt* Parser::parseLabelStatement()
{
    LabelStmt* stmt = astBuilder->create<LabelStmt>();
    FillPosition(stmt);
    stmt->label = ReadToken(TokenType::Identifier);
    ReadToken(TokenType::Colon);
    stmt->innerStmt = ParseStatement();
    return stmt;
}

DeclStmt* Parser::parseVarDeclrStatement(Modifiers modifiers)
{
    DeclStmt* varDeclrStatement = astBuilder->create<DeclStmt>();

    FillPosition(varDeclrStatement);
    auto decl = ParseDeclWithModifiers(this, currentScope->containerDecl, modifiers, nullptr);
    varDeclrStatement->decl = decl;

    if (as<VarDeclBase>(decl))
    {
    }
    else if (as<DeclGroup>(decl))
    {
    }
    else if (as<AggTypeDecl>(decl))
    {
    }
    else if (as<TypeDefDecl>(decl))
    {
    }
    else if (as<UsingDecl>(decl))
    {
    }
    else
    {
        StringBuilder sb;
        printDiagnosticArg(sb, decl->astNodeType);
        sink->diagnose(
            Diagnostics::DeclNotAllowed{.declType = sb.produceString(), .location = decl->loc});
        if (auto d = as<Decl>(decl))
            d->nestingAlreadyDiagnosed = true;
    }
    return varDeclrStatement;
}

static Expr* constructIfLetPredicate(Parser* parser, VarExpr* varExpr)
{
    // create a "var.hasValue" expression
    MemberExpr* memberExpr = parser->astBuilder->create<MemberExpr>();
    memberExpr->baseExpression = varExpr;
    parser->FillPosition(memberExpr);
    memberExpr->name = getName(parser, "hasValue");

    return memberExpr;
}

// Parse the syntax 'if (let var = X as Y)'
Stmt* Parser::parseIfLetStatement()
{
    ScopeDecl* scopeDecl = astBuilder->create<ScopeDecl>();
    pushScopeAndSetParent(scopeDecl);

    SeqStmt* newBody = astBuilder->create<SeqStmt>();

    IfStmt* ifStatement = astBuilder->create<IfStmt>();
    FillPosition(ifStatement);
    ReadToken("if");
    ReadToken(TokenType::LParent);

    auto condition = astBuilder->create<ExprConditionClause>();
    FillPosition(condition);
    ifStatement->condition = condition;

    // parse 'let var = X as Y'
    ReadToken("let");
    auto identifierToken = ReadToken(TokenType::Identifier);
    ReadToken(TokenType::OpAssign);
    auto initExpr = ParseInitExpr();

    // insert 'let tempVarDecl = X as Y;'
    auto tempVarDecl = astBuilder->create<LetDecl>();
    tempVarDecl->nameAndLoc = NameLoc(getName(this, "$OptVar"), identifierToken.getLoc());
    tempVarDecl->initExpr = initExpr;
    tempVarDecl->checkState = DeclCheckState::ReadyForParserLookup;
    AddMember(currentScope->containerDecl, tempVarDecl);

    DeclStmt* tmpVarDeclStmt = astBuilder->create<DeclStmt>();
    FillPosition(tmpVarDeclStmt);
    tmpVarDeclStmt->decl = tempVarDecl;
    newBody->stmts.add(tmpVarDeclStmt);

    // construct 'if (tempVarDecl.hasValue == true)'
    VarExpr* tempVarExpr = astBuilder->create<VarExpr>();
    tempVarExpr->scope = currentScope;
    FillPosition(tempVarExpr);
    tempVarExpr->name = tempVarDecl->getName();
    condition->expr = constructIfLetPredicate(this, tempVarExpr);

    ReadToken(TokenType::RParent);

    // Create scope for the positive statement containing the unwrapped variable.
    // The variable must be added to scope BEFORE parsing the body, because during
    // deferred parsing tryParseGenericApp may call CheckTerm which needs to find
    // the variable.
    ScopeDecl* positiveScopeDecl = astBuilder->create<ScopeDecl>();
    pushScopeAndSetParent(positiveScopeDecl);

    // Create 'let <user_var> = $OptVar.value'
    MemberExpr* memberExpr = astBuilder->create<MemberExpr>();
    memberExpr->baseExpression = tempVarExpr;
    memberExpr->name = getName(this, "value");

    auto varDecl = astBuilder->create<LetDecl>();
    varDecl->nameAndLoc = NameLoc(identifierToken.getName(), identifierToken.getLoc());
    varDecl->loc = identifierToken.getLoc();
    varDecl->initExpr = memberExpr;
    varDecl->checkState = DeclCheckState::ReadyForParserLookup;
    AddMember(positiveScopeDecl, varDecl);

    // Now parse the body with the variable in scope
    ifStatement->positiveStatement = parseControlFlowBody(ifStatement);
    // The scope of the binding ends where the body does, which is at the next token.
    SourceLoc positiveScopeEndLoc = tokenReader.peekLoc();
    PopScope();

    if (LookAheadToken("else"))
    {
        ReadToken("else");
        ifStatement->negativeStatement = parseControlFlowBody(ifStatement);
    }

    if (ifStatement->positiveStatement)
    {
        DeclStmt* varDeclrStatement = astBuilder->create<DeclStmt>();
        varDeclrStatement->loc = varDecl->loc;
        varDeclrStatement->decl = varDecl;

        SeqStmt* scopedBody = astBuilder->create<SeqStmt>();
        scopedBody->loc = identifierToken.getLoc();
        scopedBody->stmts.add(varDeclrStatement);
        scopedBody->stmts.add(ifStatement->positiveStatement);

        // Preserve the parser scope that contains the unwrapped user binding as
        // an ordinary scoped statement. Later lowering can then attach debug
        // variables for the binding to this lexical scope instead of the
        // enclosing function/block.
        BlockStmt* positiveScopeStmt = astBuilder->create<BlockStmt>();
        positiveScopeStmt->loc = identifierToken.getLoc();
        // The language server searches a block only when the cursor is between its two
        // locations, so the block needs a closing location to make the body reachable.
        positiveScopeStmt->closingSourceLoc = positiveScopeEndLoc;
        positiveScopeStmt->scopeDecl = positiveScopeDecl;
        positiveScopeStmt->body = scopedBody;
        ifStatement->positiveStatement = positiveScopeStmt;
    }

    newBody->stmts.add(ifStatement);
    PopScope();

    // The temporary that holds the tested value belongs to the scope of the whole statement,
    // so the statement is a block that owns that scope. A value that the temporary keeps alive,
    // such as a reference to an object, is then released when the `if` statement ends and not
    // when the enclosing block does.
    BlockStmt* scopeStmt = astBuilder->create<BlockStmt>();
    scopeStmt->loc = ifStatement->loc;
    // The next token bounds the statement for language-server AST searches.
    scopeStmt->closingSourceLoc = tokenReader.peekLoc();
    scopeStmt->scopeDecl = scopeDecl;
    scopeStmt->body = newBody;
    return scopeStmt;
}

Stmt* Parser::parseControlFlowBody(Stmt* parentStmt)
{
    if (LookAheadToken(TokenType::LBrace))
        return ParseStatement(parentStmt);

    // An unbraced body has the same scope as the braced form of that body. Consider:
    //
    //     value = i;
    //     if (c) int i = 1;
    //     return i;
    //
    // Both references to `i` read the outer `i`, exactly as with `if (c) { int i = 1; }`,
    // because the declaration belongs to the body's own scope rather than to the enclosing
    // block. The same holds for HLSL `for` initializers, which HLSL places in the containing
    // scope: in `for (int i = 0; i < 2; ++i) for (int i = 0; i < 3; ++i) {}`, the inner
    // initializer belongs to the outer loop's body, not to the block containing the outer loop.
    //
    // We represent the body with an ordinary `BlockStmt`, so checking (which hides a local
    // until its declaration), `defer` scoping, and debug lowering treat it exactly like a
    // braced body.
    auto blockStmt = astBuilder->create<BlockStmt>();
    FillPosition(blockStmt);
    blockStmt->scopeDecl = astBuilder->create<ScopeDecl>();
    pushScopeAndSetParent(blockStmt->scopeDecl);
    blockStmt->body = ParseStatement(parentStmt);
    // The next token bounds the implicit body for language-server AST searches.
    blockStmt->closingSourceLoc = tokenReader.peekLoc();
    PopScope();
    return blockStmt;
}

ConditionClause* Parser::parseConditionClause()
{
    bool startsWithDeclaration = doesConditionStartWithDeclaration();
    if (startsWithDeclaration && getSourceLanguage() == SourceLanguage::HLSL)
        return parseDeclConditionClause();
    return parseExprConditionClause(startsWithDeclaration);
}

ExprConditionClause* Parser::parseExprConditionClause(bool startsWithDeclaration)
{
    auto condition = astBuilder->create<ExprConditionClause>();
    FillPosition(condition);
    if (startsWithDeclaration)
    {
        // The enclosing statement still needs its closing parenthesis and body.
        // We recover with an incomplete expression and skip the declaration as a unit.
        sink->diagnose(
            Diagnostics::VariableDeclarationNotAllowedAsCondition{.location = condition->loc});
        isRecovering = true;
        TryRecoverBefore(this, TokenType::RParent);
        condition->expr = astBuilder->create<IncompleteExpr>();
        condition->expr->loc = condition->loc;
    }
    else
    {
        condition->expr = ParseExpression();
    }
    return condition;
}

// Parse the type prefix shared by declaration conditions and their lookahead.
static TypeSpec parseConditionTypeSpec(Parser* parser, Modifiers& modifiers)
{
    auto typeSpec = _parseTypeSpec(parser, modifiers);
    if (!typeSpec.decl)
        typeSpec.expr = parseBracketTypeSuffix(parser, typeSpec.expr);
    return typeSpec;
}

DeclConditionClause* Parser::parseDeclConditionClause()
{
    auto condition = astBuilder->create<DeclConditionClause>();
    FillPosition(condition);

    // A declaration condition declares one variable. We parse its type and declarator as
    // for a local declaration, including the distinction between type and declaration modifiers.
    Modifiers modifiers;
    ScopedPendingModifiers modifierContext(this, modifiers);
    modifiers = ParseModifiers(this);
    auto typeSpec = parseConditionTypeSpec(this, modifiers);
    if (typeSpec.decl)
    {
        // A type definition introduces another declaration in addition to the variable.
        StringBuilder declType;
        printDiagnosticArg(declType, typeSpec.decl->astNodeType);
        sink->diagnose(Diagnostics::DeclNotAllowed{
            .declType = declType.produceString(),
            .location = typeSpec.decl->loc});

        // The rejected definition never enters the scope. We keep the variable's
        // declarator for recovery and give it an incomplete type expression.
        typeSpec.expr = astBuilder->create<IncompleteExpr>();
        typeSpec.expr->loc = typeSpec.decl->loc;
    }
    auto initDeclarator = parseInitDeclarator(this, kDeclaratorParseOptions_None);
    if (!initDeclarator.initializer)
        ReadToken(TokenType::OpAssign);

    if (LookAheadToken(TokenType::Comma))
    {
        // A comma may begin another declarator, which the condition grammar has no slot for.
        // The statement parser still consumes the closing parenthesis after recovery.
        Unexpected(this, TokenType::RParent);
        TryRecoverBefore(this, TokenType::RParent);
    }

    // Completing the declaration makes the name available when the statement parser reads its
    // body. The initializer was parsed before that name entered the scope.
    DeclaratorInfo declaratorInfo;
    declaratorInfo.typeSpec = typeSpec.expr;
    UnwrapDeclarator(this, initDeclarator, &declaratorInfo);
    auto containerDecl = currentScope->containerDecl;
    auto decl = CreateVarDeclForContext(astBuilder, containerDecl);
    CompleteVarDecl(this, decl, declaratorInfo);
    CompleteDecl(this, decl, containerDecl, modifiers, nullptr);
    condition->decl = decl;
    return condition;
}

bool Parser::doesConditionStartWithDeclaration()
{
    // We first look for tokens that can separate a declaration from an expression.
    switch (tokenReader.peekTokenType())
    {
    case TokenType::Identifier:
    case TokenType::Scope:
    case TokenType::LBracket:
        break;
    default:
        return false;
    }

    // An initialized declarator needs an `=` outside any brackets or parentheses.
    // Adjacent names also warrant a probe, so we can diagnose a missing initializer in
    // `if (int count)`. The final parenthesis bounds both probes on malformed input.
    bool hasDeclarationTokens = false;
    TokenReader conditionEnd = tokenReader;
    while (!IsClosingToken(conditionEnd.peekTokenType()))
    {
        if (conditionEnd.peekTokenType() == TokenType::OpAssign)
            hasDeclarationTokens = true;
        if (SkipBalancedToken(&conditionEnd) == TokenType::Identifier)
        {
            if (conditionEnd.peekTokenType() == TokenType::Identifier)
                hasDeclarationTokens = true;
        }
    }
    if (!hasDeclarationTokens || conditionEnd.peekTokenType() != TokenType::RParent)
        return false;

    TokenSpan tokens;
    tokens.m_begin = tokenReader.m_cursor;
    tokens.m_end = conditionEnd.m_cursor + 1;

    // We try the type and declarator without parsing the initializer. If either
    // prefix is missing, the real parser starts over with the expression grammar.
    DiagnosticSink declSink(sink->getSourceManager(), nullptr);
    auto declProbe = makeConditionLookaheadParser(tokens, &declSink);
    Modifiers modifiers;
    ScopedPendingModifiers declModifierContext(&declProbe, modifiers);
    modifiers = ParseModifiers(&declProbe);
    parseConditionTypeSpec(&declProbe, modifiers);
    if (declSink.getErrorCount() != 0)
        return false;

    auto declarator = parseSemanticDeclarator(&declProbe, kDeclaratorParseOptions_None);
    if (!declarator.declarator || declSink.getErrorCount() != 0)
        return false;
    auto afterDeclarator = declProbe.tokenReader.peekTokenType();
    if (afterDeclarator != TokenType::OpAssign && afterDeclarator != TokenType::RParent)
        return false;

    // A declarator can overlap with expression syntax. In
    // `if (getBuffer(i)[0] = 1, i > 0)`, for example, the apparent type is a
    // function name and the apparent declarator looks like `(i)[0]`. We prefer a
    // complete expression parse if it can serve as a predicate. A bare assignment
    // fails that rule, but an assignment within a comma expression does not.
    DiagnosticSink exprSink(sink->getSourceManager(), nullptr);
    auto exprProbe = makeConditionLookaheadParser(tokens, &exprSink);
    // `parseOptionalInheritanceClause` can run for inline types in expressions.
    // The expression probe has no declaration modifiers to pass to it.
    Modifiers emptyModifiers;
    ScopedPendingModifiers exprModifierContext(&exprProbe, emptyModifiers);
    auto expr = exprProbe.ParseExpression();
    if (exprSink.getErrorCount() != 0)
        return true;
    if (!exprProbe.LookAheadToken(TokenType::RParent))
        return true;
    return as<AssignExpr>(expr) != nullptr;
}

Parser Parser::makeConditionLookaheadParser(TokenSpan const& tokens, DiagnosticSink* probeSink)
{
    // Parsing can introduce declarations or change the module's language version.
    // The probe can look up names through the live lexical scope, but its declaration
    // containers belong to a private module. It has no semantic visitor.
    Parser probe(astBuilder, tokens, probeSink, outerScope, options);
    probe.namePool = namePool;
    probe.shouldDeferLambdaBodies = true;
    probe.currentModule = astBuilder->create<ModuleDecl>();
    if (currentModule)
    {
        probe.currentModule->languageVersion = currentModule->languageVersion;
        probe.currentModule->ownedScope = currentModule->ownedScope;
    }
    else
    {
        probe.currentModule->ownedScope = outerScope;
    }

    auto scopeDecl = astBuilder->create<ScopeDecl>();
    scopeDecl->parentDecl = probe.currentModule;
    probe.PushScope(currentScope);
    probe.PushScope(scopeDecl);
    return probe;
}

void Parser::maybePushConditionScope(ScopeStmt* stmt)
{
    if (getSourceLanguage() == SourceLanguage::HLSL)
    {
        stmt->scopeDecl = astBuilder->create<ScopeDecl>();
        pushScopeAndSetParent(stmt->scopeDecl);
    }
}

void Parser::popConditionScope(ScopeStmt* stmt)
{
    if (stmt->scopeDecl)
    {
        SLANG_ASSERT(currentScope == stmt->scopeDecl->ownedScope);
        PopScope();
    }
}

IfStmt* Parser::parseIfStatement()
{
    IfStmt* ifStatement = astBuilder->create<IfStmt>();
    FillPosition(ifStatement);
    ReadToken("if");
    ReadToken(TokenType::LParent);
    maybePushConditionScope(ifStatement);
    ifStatement->condition = parseConditionClause();
    ReadToken(TokenType::RParent);
    ifStatement->positiveStatement = parseControlFlowBody(ifStatement);
    if (LookAheadToken("else"))
    {
        ReadToken("else");
        ifStatement->negativeStatement = parseControlFlowBody(ifStatement);
    }
    popConditionScope(ifStatement);
    ifStatement->afterLoc = tokenReader.peekLoc();

    return ifStatement;
}

ForStmt* Parser::ParseForStatement()
{
    ScopeDecl* scopeDecl = astBuilder->create<ScopeDecl>();

    // HLSL implements the bad approach to scoping a `for` loop
    // variable, and we want to respect that, but *only* when
    // parsing HLSL code.
    //

    bool brokenScoping = getSourceLanguage() == SourceLanguage::HLSL;

    // We will create a distinct syntax node class for the unscoped
    // case, just so that we can correctly handle it in downstream
    // logic.
    //
    ForStmt* stmt = nullptr;
    if (brokenScoping)
    {
        stmt = astBuilder->create<UnscopedForStmt>();
    }
    else
    {
        stmt = astBuilder->create<ForStmt>();
    }

    stmt->scopeDecl = scopeDecl;

    if (!brokenScoping)
        pushScopeAndSetParent(scopeDecl);
    FillPosition(stmt);
    ReadToken("for");
    ReadToken(TokenType::LParent);
    if (!LookAheadToken(TokenType::Semicolon))
    {
        // Only variables completed for this initializer's own container receive the attribute.
        // Saving the previous container also keeps nested initializer parsing independent.
        auto previousInitializerContainer = hlslForLoopInitializerContainer;
        hlslForLoopInitializerContainer = brokenScoping ? currentScope->containerDecl : nullptr;
        stmt->initialStatement = ParseStatement();
        hlslForLoopInitializerContainer = previousInitializerContainer;
        if (as<DeclStmt>(stmt->initialStatement) || as<ExpressionStmt>(stmt->initialStatement))
        {
            // These are the only allowed form of initial statements of a for loop.
        }
        else
        {
            sink->diagnose(Diagnostics::UnexpectedTokenExpectedTokenType{
                .actualToken = "statement",
                .expectedToken = "expression",
                .location = stmt->initialStatement->loc});
        }
    }
    else
    {
        ReadToken(TokenType::Semicolon);
    }
    if (!LookAheadToken(TokenType::Semicolon))
        stmt->predicateExpression = ParseExpression();
    ReadToken(TokenType::Semicolon);
    if (!LookAheadToken(TokenType::RParent))
        stmt->sideEffectExpression = ParseExpression();
    ReadToken(TokenType::RParent);
    stmt->statement = parseControlFlowBody();

    if (!brokenScoping)
        PopScope();

    return stmt;
}

WhileStmt* Parser::ParseWhileStatement()
{
    WhileStmt* whileStatement = astBuilder->create<WhileStmt>();
    FillPosition(whileStatement);
    ReadToken("while");
    ReadToken(TokenType::LParent);
    maybePushConditionScope(whileStatement);
    whileStatement->condition = parseConditionClause();
    ReadToken(TokenType::RParent);
    whileStatement->statement = parseControlFlowBody();
    popConditionScope(whileStatement);
    return whileStatement;
}

DoWhileStmt* Parser::ParseDoWhileStatement(Stmt* body)
{
    DoWhileStmt* doWhileStatement = astBuilder->create<DoWhileStmt>();
    FillPosition(doWhileStatement);
    doWhileStatement->statement = body;
    ReadToken("while");
    ReadToken(TokenType::LParent);
    doWhileStatement->condition = parseExprConditionClause(doesConditionStartWithDeclaration());
    ReadToken(TokenType::RParent);
    ReadToken(TokenType::Semicolon);
    return doWhileStatement;
}

CatchStmt* Parser::ParseDoCatchStatement(Stmt* body)
{
    for (;;)
    {
        ScopeDecl* scopeDecl = astBuilder->create<ScopeDecl>();
        pushScopeAndSetParent(scopeDecl);

        CatchStmt* catchStatement = astBuilder->create<CatchStmt>();
        FillPosition(catchStatement);
        ReadToken("catch");

        // Optional error parameter. If not given, the catch catches all error
        // types.
        if (AdvanceIf(this, TokenType::LParent))
        {
            ParamDecl* errorVar = parseModernParamDecl(this);
            catchStatement->errorVar = errorVar;
            AddMember(scopeDecl, errorVar);
            ReadToken(TokenType::RParent);
        }

        catchStatement->tryBody = body;
        catchStatement->handleBody = parseControlFlowBody();

        PopScope();

        if (!LookAheadToken("catch"))
            return catchStatement;

        // Use this catch as the body for the next one, if multiple are chained.
        body = catchStatement;
    }
}

Stmt* Parser::ParseDoStatement()
{
    SourceLoc position = tokenReader.peekLoc();
    ReadToken("do");
    Stmt* statement = parseControlFlowBody();
    if (LookAheadToken("while"))
    {
        Stmt* whileStatement = ParseDoWhileStatement(statement);
        whileStatement->loc = position;
        return whileStatement;
    }
    else if (LookAheadToken("catch"))
    {
        return ParseDoCatchStatement(statement);
    }
    else
    {
        Unexpected(this, "while' or 'catch");
        return statement;
    }
}

BreakStmt* Parser::ParseBreakStatement()
{
    BreakStmt* breakStatement = astBuilder->create<BreakStmt>();
    FillPosition(breakStatement);
    ReadToken("break");
    if (LookAheadToken(TokenType::Identifier))
    {
        breakStatement->targetLabel = ReadToken();
    }
    ReadToken(TokenType::Semicolon);
    return breakStatement;
}

ContinueStmt* Parser::ParseContinueStatement()
{
    ContinueStmt* continueStatement = astBuilder->create<ContinueStmt>();
    FillPosition(continueStatement);
    ReadToken("continue");
    ReadToken(TokenType::Semicolon);
    return continueStatement;
}

ReturnStmt* Parser::ParseReturnStatement()
{
    ReturnStmt* returnStatement = astBuilder->create<ReturnStmt>();
    FillPosition(returnStatement);
    ReadToken("return");
    if (!LookAheadToken(TokenType::Semicolon))
        returnStatement->expression = ParseExpression();
    ReadToken(TokenType::Semicolon);
    return returnStatement;
}

DeferStmt* Parser::ParseDeferStatement()
{
    DeferStmt* deferStatement = astBuilder->create<DeferStmt>();
    FillPosition(deferStatement);
    ReadToken("defer");
    deferStatement->statement = parseControlFlowBody();
    return deferStatement;
}

ThrowStmt* Parser::ParseThrowStatement()
{
    ThrowStmt* throwStatement = astBuilder->create<ThrowStmt>();
    FillPosition(throwStatement);
    ReadToken("throw");
    throwStatement->expression = ParseExpression();
    ReadToken(TokenType::Semicolon);
    return throwStatement;
}

ExpressionStmt* Parser::ParseExpressionStatement()
{
    ExpressionStmt* statement = astBuilder->create<ExpressionStmt>();

    FillPosition(statement);
    statement->expression = ParseExpression();

    ReadToken(TokenType::Semicolon);
    return statement;
}

// '__requireCapability' '(' identifier (',' identifier)* ')' ';'
RequireCapabilityStmt* Parser::ParseRequireCapabilityStatement()
{
    RequireCapabilityStmt* statement = astBuilder->create<RequireCapabilityStmt>();
    FillPosition(statement);
    ReadToken("__requireCapability");

    ReadToken(TokenType::LParent);

    while (true)
    {
        Token capToken = ReadToken(TokenType::Identifier);
        if (capToken.getTypeTag() != TokenType::Identifier)
            break;

        UnownedStringSlice capNameStr = capToken.getLogicalSpelling();
        CapabilityName capName = findCapabilityName(capNameStr);
        if (capName != CapabilityName::Invalid)
            statement->requiredCaps.add(capToken);
        else
            sink->diagnose(Diagnostics::UnknownCapability{
                .capability = capNameStr,
                .location = capToken.getLoc()});

        if (!AdvanceIf(this, TokenType::Comma))
            break;
    }

    ReadToken(TokenType::RParent);
    ReadToken(TokenType::Semicolon);

    return statement;
}

ParamDecl* Parser::ParseParameter()
{
    ParamDecl* parameter = astBuilder->create<ParamDecl>();
    parameter->modifiers = ParseModifiers(this, LookupMask::SyntaxDecl);
    currentLookupScope = currentScope->parent;
    _parseTraditionalParamDeclCommonBase(this, parameter, kDeclaratorParseOption_AllowEmpty);
    resetLookupScope();
    return parameter;
}

/// Parse an "atomic" type expression.
///
/// An atomic type expression is a type specifier followed by an optional
/// body in the case of a `struct`, `enum`, etc.
///
/// In this function, we'll always parse the full atomic type declaration
/// syntax, even when a declaration of a new type is not allowed. This gives
/// better diagnostics.
///
static Expr* _parseAtomicTypeExpr(Parser* parser, bool allowDecl)
{
    auto typeSpec = _parseTypeSpec(parser);
    if (typeSpec.decl)
    {
        if (!allowDecl)
        {
            StringBuilder sb;
            printDiagnosticArg(sb, typeSpec.decl->astNodeType);
            parser->sink->diagnose(Diagnostics::DeclNotAllowed{
                .declType = sb.produceString(),
                .location = typeSpec.decl->loc});
        }

        AddMember(parser->currentScope, typeSpec.decl);
    }
    return typeSpec.expr;
}

/// Parse a postfix type expression.
///
/// A postfix type expression is an atomic type expression followed
/// by zero or more postfix suffixes like array brackets.
///
static Expr* _parsePostfixTypeExpr(Parser* parser, bool allowDecl)
{
    auto typeExpr = _parseAtomicTypeExpr(parser, allowDecl);
    return parsePostfixTypeSuffix(parser, typeExpr);
}

static Expr* _parseInfixTypeExpr(Parser* parser, bool allowDecl);

static Expr* _parseInfixTypeExprSuffix(Parser* parser, Expr* leftExpr, bool allowDecl)
{
    for (;;)
    {
        // As long as the next token is an `&`, we will try
        // to gobble up another type expression and form
        // a conjunction type expression.

        auto loc = peekToken(parser).getLoc();
        if (AdvanceIf(parser, TokenType::OpBitAnd))
        {
            auto rightExpr = _parsePostfixTypeExpr(parser, allowDecl);

            auto andExpr = parser->astBuilder->create<AndTypeExpr>();
            andExpr->loc = loc;
            andExpr->left = TypeExp(leftExpr);
            andExpr->right = TypeExp(rightExpr);
            leftExpr = andExpr;
        }
        else
        {
            break;
        }
    }

    return leftExpr;
}

/// Parse an infix type expression.
///
/// Currently, the only infix type expressions we support are the `&`
/// operator for forming interface conjunctions and the `->` operator
/// for functions.
///
static Expr* _parseInfixTypeExpr(Parser* parser, bool allowDecl)
{
    auto leftExpr = _parsePostfixTypeExpr(parser, allowDecl);
    return _parseInfixTypeExprSuffix(parser, leftExpr, allowDecl);
}

Expr* Parser::ParseType()
{
    return _parseInfixTypeExpr(this, false);
}

Expr* Parser::ParseTypeAllowDecl()
{
    return _parseInfixTypeExpr(this, true);
}

TypeExp Parser::ParseTypeExp()
{
    return TypeExp(ParseType());
}

TypeExp Parser::ParseTypeExpAllowDecl()
{
    return TypeExp(ParseTypeAllowDecl());
}

enum class Associativity
{
    Left,
    Right
};


Associativity GetAssociativityFromLevel(Precedence level)
{
    if (level == Precedence::Assignment)
        return Associativity::Right;
    else
        return Associativity::Left;
}

Precedence GetOpLevel(Parser* parser, const Token& token)
{
    switch (token.getTypeTag())
    {
    case TokenType::QuestionMark:
        return Precedence::TernaryConditional;
    case TokenType::Comma:
        return Precedence::Comma;
    case TokenType::OpAssign:
    case TokenType::OpMulAssign:
    case TokenType::OpDivAssign:
    case TokenType::OpAddAssign:
    case TokenType::OpSubAssign:
    case TokenType::OpModAssign:
    case TokenType::OpShlAssign:
    case TokenType::OpShrAssign:
    case TokenType::OpOrAssign:
    case TokenType::OpAndAssign:
    case TokenType::OpXorAssign:
        return Precedence::Assignment;
    case TokenType::OpOr:
        return Precedence::LogicalOr;
    case TokenType::OpAnd:
        return Precedence::LogicalAnd;
    case TokenType::OpBitOr:
        return Precedence::BitOr;
    case TokenType::OpBitXor:
        return Precedence::BitXor;
    case TokenType::OpBitAnd:
        return Precedence::BitAnd;
    case TokenType::OpEql:
    case TokenType::OpNeq:
        return Precedence::EqualityComparison;
    case TokenType::OpGreater:
    case TokenType::OpGeq:
        // When `genericDepth` is zero, `>` and `>=` have `RelationalComparison` precedence.
        // In `F<1>`, `>` closes a generic argument list. It can also close a generic parameter
        // list after a default expression. At positive depth, we return `Invalid` for both
        // tokens so the infix parser stops with the token unread. `parseGenericApp` and
        // `ParseGenericDeclImpl` consume `>` as the closer and diagnose an expected `>` at `>=`.
        if (parser->genericDepth > 0)
            return Precedence::Invalid;
        ; // fall-thru
    case TokenType::OpLeq:
    case TokenType::OpLess:
        return Precedence::RelationalComparison;
    case TokenType::OpRsh:
        // When `genericDepth` is zero, `>>` has `BitShift` precedence. In `Outer<Inner<2>>`,
        // `parseGenericApp` uses the first `>` to close `Inner<2>` and leaves the second `>`
        // for the outer application. At positive depth, we return `Invalid` so the infix
        // parser stops with the token unread.
        if (parser->genericDepth > 0)
            return Precedence::Invalid;
        ; // fall-thru
    case TokenType::OpLsh:
        return Precedence::BitShift;
    case TokenType::OpAdd:
    case TokenType::OpSub:
        return Precedence::Additive;
    case TokenType::OpMul:
    case TokenType::OpDiv:
    case TokenType::OpMod:
        return Precedence::Multiplicative;
    default:
        {
            const auto content = token.getLogicalSpelling();
            if (content == "is" || content == "as")
            {
                return Precedence::RelationalComparison;
            }
            return Precedence::Invalid;
        }
    }
}

static Expr* parseOperator(Parser* parser)
{
    auto opToken = parser->ReadToken();
    auto spelling = opToken.getTypeTag() == TokenType::QuestionMark
                        ? UnownedStringSlice::fromLiteral("?:")
                        : opToken.getLogicalSpelling();

    auto opExpr = parser->astBuilder->create<VarExpr>();
    opExpr->name = getName(parser, spelling);
    opExpr->scope = parser->currentScope;
    opExpr->loc = opToken.getLoc();

    return opExpr;
}

static Expr* createInfixExpr(Parser* parser, Expr* left, Expr* op, Expr* right)
{
    InfixExpr* expr = parser->astBuilder->create<InfixExpr>();
    expr->loc = op->loc;
    expr->functionExpr = op;
    expr->arguments.add(left);
    expr->arguments.add(right);
    return expr;
}

static Expr* parseInfixExprWithPrecedence(Parser* parser, Expr* inExpr, Precedence prec)
{
    auto expr = inExpr;
    for (;;)
    {
        auto opToken = parser->tokenReader.peekToken();
        auto opPrec = GetOpLevel(parser, opToken);
        if (opPrec < prec)
            break;

        // Special case the "is" and "as" operators.
        if (opToken.getTypeTag() == TokenType::Identifier)
        {
            const auto content = opToken.getLogicalSpelling();

            if (content == "is")
            {
                auto isExpr = parser->astBuilder->create<IsTypeExpr>();
                isExpr->value = expr;
                parser->ReadToken();
                isExpr->typeExpr = parser->ParseTypeExp();
                isExpr->loc = opToken.getLoc();
                expr = isExpr;
                continue;
            }
            else if (content == "as")
            {
                auto asExpr = parser->astBuilder->create<AsTypeExpr>();
                asExpr->value = expr;
                parser->ReadToken();
                asExpr->typeExpr = parser->ParseType();
                asExpr->loc = opToken.getLoc();
                expr = asExpr;
                continue;
            }
        }

        auto op = parseOperator(parser);

        // Special case the `?:` operator since it is the
        // one non-binary case we need to deal with.
        if (opToken.getTypeTag() == TokenType::QuestionMark)
        {
            SelectExpr* select = parser->astBuilder->create<SelectExpr>();
            select->loc = op->loc;
            select->functionExpr = op;

            select->arguments.add(expr);

            select->arguments.add(parser->ParseExpression(opPrec));
            parser->ReadToken(TokenType::Colon);
            select->arguments.add(parser->ParseExpression(opPrec));

            expr = select;
            continue;
        }

        auto right = parser->ParseLeafExpression();

        for (;;)
        {
            auto nextOpPrec = GetOpLevel(parser, parser->tokenReader.peekToken());

            if ((GetAssociativityFromLevel(nextOpPrec) == Associativity::Right)
                    ? (nextOpPrec < opPrec)
                    : (nextOpPrec <= opPrec))
                break;

            right = parseInfixExprWithPrecedence(parser, right, nextOpPrec);
        }

        if (opToken.getTypeTag() == TokenType::OpAssign)
        {
            AssignExpr* assignExpr = parser->astBuilder->create<AssignExpr>();
            assignExpr->loc = op->loc;
            assignExpr->left = expr;
            assignExpr->right = right;

            expr = assignExpr;
        }
        else
        {
            expr = createInfixExpr(parser, expr, op, right);
        }
    }
    return expr;
}

Expr* Parser::ParseExpression(Precedence level)
{
    auto expr = ParseLeafExpression();
    return parseInfixExprWithPrecedence(this, expr, level);
}

// We *might* be looking at an application of a generic to arguments,
// but we need to disambiguate to make sure.
static Expr* maybeParseGenericApp(
    Parser* parser,

    // TODO: need to support more general expressions here
    Expr* base)
{
    if (peekTokenType(parser) != TokenType::OpLess)
        return base;
    return tryParseGenericApp(parser, base);
}

static Expr* parsePrefixExpr(Parser* parser);

// Parse OOP `this` expression syntax
static NodeBase* parseThisExpr(Parser* parser, void* /*userData*/)
{
    ThisExpr* expr = parser->astBuilder->create<ThisExpr>();
    expr->scope = parser->currentScope;
    return expr;
}

static NodeBase* parseReturnValExpr(Parser* parser, void* /*userData*/)
{
    ReturnValExpr* expr = parser->astBuilder->create<ReturnValExpr>();
    expr->scope = parser->currentScope;
    return expr;
}

static Expr* parseBoolLitExpr(Parser* parser, bool value)
{
    BoolLiteralExpr* expr = parser->astBuilder->create<BoolLiteralExpr>();
    expr->value = value;
    return expr;
}

static NodeBase* parseTrueExpr(Parser* parser, void* /*userData*/)
{
    return parseBoolLitExpr(parser, true);
}

static NodeBase* parseFalseExpr(Parser* parser, void* /*userData*/)
{
    return parseBoolLitExpr(parser, false);
}

static NodeBase* parseNullPtrExpr(Parser* parser, void* /*userData*/)
{
    return parser->astBuilder->create<NullPtrLiteralExpr>();
}

static NodeBase* parseNoneExpr(Parser* parser, void* /*userData*/)
{
    return parser->astBuilder->create<NoneLiteralExpr>();
}

static NodeBase* parseSizeOfExpr(Parser* parser, void* /*userData*/)
{
    // We could have a type or a variable or an expression
    SizeOfExpr* sizeOfExpr = parser->astBuilder->create<SizeOfExpr>();

    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    // The return type is always a Int
    sizeOfExpr->type = parser->astBuilder->getIntType();

    sizeOfExpr->value = parser->ParseArgExpr();

    if (AdvanceIf(parser, TokenType::Comma))
    {
        // If there is a comma, assume we also have an explicitly specified data layout.
        sizeOfExpr->dataLayout = parser->ParseArgExpr();
    }

    parser->ReadMatchingToken(TokenType::RParent);

    return sizeOfExpr;
}

static NodeBase* parseAlignOfExpr(Parser* parser, void* /*userData*/)
{
    AlignOfExpr* alignOfExpr = parser->astBuilder->create<AlignOfExpr>();

    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    // The return type is always a Int
    alignOfExpr->type = parser->astBuilder->getIntType();

    alignOfExpr->value = parser->ParseArgExpr();

    if (AdvanceIf(parser, TokenType::Comma))
    {
        // If there is a comma, assume we also have an explicitly specified data layout.
        alignOfExpr->dataLayout = parser->ParseArgExpr();
    }

    parser->ReadMatchingToken(TokenType::RParent);

    return alignOfExpr;
}

static NodeBase* parseIndexOfTypeInPackExpr(Parser* parser, void* /*userData*/)
{
    auto expr = parser->astBuilder->create<IndexOfTypeInPackExpr>();
    parser->ReadToken(TokenType::OpLess);
    parser->genericDepth++;
    expr->elementType.exp = _parseGenericArg(parser);
    parser->ReadToken(TokenType::Comma);
    expr->packType.exp = _parseGenericArg(parser);
    parser->genericDepth--;
    parseGenericClose(parser);
    return expr;
}

static NodeBase* parseCountOfExpr(Parser* parser, void* /*userData*/)
{
    // We could have a type or a variable or an expression
    CountOfExpr* countOfExpr = parser->astBuilder->create<CountOfExpr>();

    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    // The return type is always an Int
    countOfExpr->type = parser->astBuilder->getIntType();

    countOfExpr->value = parser->ParseExpression();

    parser->ReadMatchingToken(TokenType::RParent);

    return countOfExpr;
}

template<typename TExpr>
static NodeBase* parsePackQueryExprImpl(Parser* parser)
{
    TExpr* expr = parser->astBuilder->create<TExpr>();
    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);
    expr->value = parser->ParseExpression();
    parser->ReadMatchingToken(TokenType::RParent);
    return expr;
}

template<typename TExpr>
static NodeBase* parseShapePackTransformExprImpl(Parser* parser, int argCount)
{
    TExpr* expr = parser->astBuilder->create<TExpr>();
    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);
    for (int i = 0; i < argCount; ++i)
    {
        if (i != 0)
            parser->ReadMatchingToken(TokenType::Comma);
        expr->args.add(parser->ParseArgExpr());
    }
    parser->ReadMatchingToken(TokenType::RParent);
    return expr;
}

static NodeBase* parseFirstExpr(Parser* parser, void* /*userData*/)
{
    return parsePackQueryExprImpl<FirstExpr>(parser);
}

static NodeBase* parseLastExpr(Parser* parser, void* /*userData*/)
{
    return parsePackQueryExprImpl<LastExpr>(parser);
}

static NodeBase* parseTrimFirstExpr(Parser* parser, void* /*userData*/)
{
    return parsePackQueryExprImpl<TrimFirstExpr>(parser);
}

static NodeBase* parseTrimLastExpr(Parser* parser, void* /*userData*/)
{
    return parsePackQueryExprImpl<TrimLastExpr>(parser);
}

static NodeBase* parseShapeConcatExpr(Parser* parser, void* /*userData*/)
{
    return parseShapePackTransformExprImpl<ShapeConcatExpr>(parser, 3);
}

static NodeBase* parseShapePermuteExpr(Parser* parser, void* /*userData*/)
{
    return parseShapePackTransformExprImpl<ShapePermuteExpr>(parser, 2);
}

static NodeBase* parseShapeSwapExpr(Parser* parser, void* /*userData*/)
{
    return parseShapePackTransformExprImpl<ShapeSwapExpr>(parser, 3);
}

static NodeBase* parseShapeReduceExpr(Parser* parser, void* /*userData*/)
{
    return parseShapePackTransformExprImpl<ShapeReduceExpr>(parser, 2);
}

static NodeBase* parsePackBranchTypeExpr(Parser* parser, void* /*userData*/)
{
    auto expr = parser->astBuilder->create<PackBranchTypeExpr>();
    parser->ReadMatchingToken(TokenType::LParent);
    expr->packOperand = parser->ParseTypeExp();
    parser->ReadMatchingToken(TokenType::Comma);
    expr->emptyType = parser->ParseTypeExp();
    parser->ReadMatchingToken(TokenType::Comma);
    expr->nonEmptyType = parser->ParseTypeExp();
    parser->ReadMatchingToken(TokenType::RParent);
    return expr;
}

static NodeBase* parseFloatAsIntExpr(Parser* parser, void* /*userData*/)
{
    FloatBitCastExpr* expr = parser->astBuilder->create<FloatBitCastExpr>();

    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);

    // Parse the argument expression
    // The result type will be determined during semantic checking based on the input type
    expr->value = parser->ParseExpression();

    parser->ReadMatchingToken(TokenType::RParent);

    return expr;
}

static NodeBase* parseAddressOfExpr(Parser* parser, void* /*userData*/)
{
    // We could have a type or a variable or an expression
    AddressOfExpr* addressOfExpr = parser->astBuilder->create<AddressOfExpr>();

    parser->ReadMatchingToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);
    addressOfExpr->arg = parser->ParseExpression();
    parser->ReadMatchingToken(TokenType::RParent);
    return addressOfExpr;
}

static NodeBase* parseTryExpr(Parser* parser, void* /*userData*/)
{
    auto tryExpr = parser->astBuilder->create<TryExpr>();
    tryExpr->tryClauseType = TryClauseType::Standard;
    tryExpr->base = parser->ParseLeafExpression();
    tryExpr->scope = parser->currentScope;
    return tryExpr;
}

static NodeBase* parseTreatAsDifferentiableExpr(Parser* parser, void* /*userData*/)
{
    auto noDiffExpr = parser->astBuilder->create<TreatAsDifferentiableExpr>();
    noDiffExpr->innerExpr = parser->ParseLeafExpression();
    noDiffExpr->scope = parser->currentScope;
    noDiffExpr->flavor = TreatAsDifferentiableExpr::Flavor::NoDiff;
    return noDiffExpr;
}

static IntegerLiteralValue _fixIntegerLiteral(
    BaseType baseType,
    IntegerLiteralValue value,
    Token* token,
    DiagnosticSink* sink)
{
    // TODO(JS):
    // It is worth noting here that because of the way that the lexer works, that literals
    // are always handled as if they are positive (a preceding - is taken as a negate on a
    // positive value).
    // The code here is designed to work with positive and negative values, as this behavior
    // might change in the future, and is arguably more 'correct'.

    const BaseTypeInfo& info = BaseTypeInfo::getInfo(baseType);
    SLANG_ASSERT(info.flags & BaseTypeInfo::Flag::Integer);
    SLANG_COMPILE_TIME_ASSERT(sizeof(value) == sizeof(uint64_t));

    // If the type is 64 bits, do nothing, we'll assume all is good
    if (baseType != BaseType::Void && info.sizeInBytes != sizeof(value))
    {
        const IntegerLiteralValue signBit = IntegerLiteralValue(1) << (8 * info.sizeInBytes - 1);
        // Same as (~IntegerLiteralValue(0)) << (8 * info.sizeInBytes);, without the need for
        // variable shift
        const IntegerLiteralValue mask = -(signBit + signBit);

        IntegerLiteralValue truncatedValue = value;
        // If it's signed, and top bit is set, sign extend it negative
        if (info.flags & BaseTypeInfo::Flag::Signed)
        {
            // Sign extend
            truncatedValue = (value & signBit) ? (value | mask) : (value & ~mask);
        }
        else
        {
            // 0 top bits
            truncatedValue = value & ~mask;
        }

        const IntegerLiteralValue maskedValue = value & mask;

        // If the masked value is 0 or equal to the mask, we 'assume' no information is
        // lost
        // This allows for example -1u, to give 0xffffffff
        // It also means 0xffffffffffffffffu will give 0xffffffff, without a warning.
        if ((!(maskedValue == 0 || maskedValue == mask)) && sink && token)
        {
            // Output a warning that number has been altered
            sink->diagnose(Diagnostics::IntegerLiteralTruncated{
                .literal = String(token->getLogicalSpelling()),
                .type = String(BaseTypeInfo::asText(baseType)),
                .truncatedValue = String(truncatedValue),
                .location = token->getLoc()});
        }

        value = truncatedValue;
    }

    return value;
}

static bool _isCast(Parser* parser, Expr* expr)
{
    // These nodes always denote types, so a following `+` or `-` starts a unary cast operand.
    if (as<PointerTypeExpr>(expr) || as<HLSLUnsignedTypeExpr>(expr))
    {
        return true;
    }

    // We can't just look at expr and look up if it's a type, because we allow
    // out-of-order declarations. So to a first approximation we'll try and
    // determine if it is a cast via a heuristic based on what comes next

    TokenType tokenType = peekTokenType(parser);

    // Expression
    // ==========
    //
    // Misc: ; ) [ ] , . = ? (ternary) { } ++ -- ->
    // Binary ops: * / | & ^ % << >>
    // Logical ops: || &&
    // Comparisons: != == < > <= =>
    //
    // Any assign op
    //
    // If we don't have pointers then
    // & : (Thing::Another) &v
    // * : (Thing::Another)*ptr is a cast.
    //
    // Cast
    // ====
    //
    // Misc: (
    // Identifier, Literal
    // Unary ops: !, ~
    //
    // Ambiguous
    // =========
    //
    // - : Can be unary and therefore a cast or a binary subtract, and therefore an expression
    // + : Can be unary and therefore could be a cast, or a binary add and therefore an
    // expression
    //
    // Arbitrary
    // =========
    //
    // End of file, End of directive, Invalid, :, ::

    switch (tokenType)
    {
    case TokenType::FloatingPointLiteral:
    case TokenType::CharLiteral:
    case TokenType::IntegerLiteral:
    case TokenType::Identifier:
    case TokenType::OpNot:
    case TokenType::OpBitNot:
        {
            // If followed by one of these, must be a cast
            return true;
        }
    case TokenType::LParent:
        {
            // If we are followed by ( it might not be a cast - it could be a call invocation.
            // BUT we can always *assume* it is a call, because such a 'call' will be correctly
            // handled as a cast if necessary later.
            return false;
        }
    case TokenType::OpAdd:
    case TokenType::OpSub:
    case TokenType::OpMul:
    case TokenType::OpBitAnd:
        {
            // + - are ambiguous, it could be a binary + or - so -> expression, or unary -> cast
            //
            // (Some::Stuff) + 3
            // (Some::Stuff) - 3
            // Strictly I can only tell if this is an expression or a cast if I know Some::Stuff
            // is a type or not but we can't know here in general because we allow out-of-order
            // declarations.

            // If we can determine it's a type, then it must be a cast, and we are done.
            //
            // NOTE! This test can only determine if it's a type *iff* it has already been
            // defined. A future out of order declaration, will not be correctly found here.
            //
            // This means the semantics change depending on the order of definition (!)
            Decl* decl = _tryResolveDecl(parser, expr);
            // If we can find the decl-> we can resolve unambiguously
            if (decl)
            {
                return _isType(decl);
            }

            // Now we use a heuristic.
            //
            // Whitespace before, whitespace after->binary
            // No whitespace before, no whitespace after->binary
            // Otherwise->unary
            //
            // Unary -> cast, binary -> expression.
            //
            // Ie:
            // (Some::Stuff) +3  - must be a cast
            // (Some::Stuff)+ 3  - must be a cast (?) This is a bit odd.
            // (Some::Stuff) + 3 - must be an expression.
            // (Some::Stuff)+3 - must be an expression.

            // TODO(JS): This covers the (SomeScope::Identifier) case
            //
            // But perhaps there other ways of referring to types, that this now misses? With
            // associated types/generics perhaps.
            //
            // For now we'll assume it's not a cast if it's not a StaticMemberExpr
            // The reason for the restriction (which perhaps can be broadened), is we don't
            // want the interpretation of something in parentheses to be determined by something
            // as common as + or - whitespace.

            if (const auto staticMemberExpr = dynamicCast<StaticMemberExpr>(expr); staticMemberExpr)
            {
                // Apply the heuristic:
                TokenReader::ParsingCursor cursor = parser->tokenReader.getCursor();
                // Skip the + or -
                const Token opToken = advanceToken(parser);
                // Peek the next token to see if it was preceded by white space
                const Token nextToken = peekToken(parser);

                // Rewind
                parser->tokenReader.setCursor(cursor);

                const bool isBinary = (nextToken.getFlags() & TokenFlag::AfterWhitespace) ==
                                      (opToken.getFlags() & TokenFlag::AfterWhitespace);

                // If it's binary it's not a cast
                return !isBinary;
            }
            break;
        }
    default:
        break;
    }

    // We'll assume it's not a cast
    return false;
}

template<typename FIsValidFollowToken>
static bool tryParseExpression(
    Parser* parser,
    Expr*& outExpr,
    Precedence exprLevel,
    const FIsValidFollowToken& isValidFollowToken)
{
    auto cursor = parser->tokenReader.getCursor();
    auto isRecovering = parser->isRecovering;
    auto oldSink = parser->sink;
    DiagnosticSink newSink(parser->sink->getSourceManager(), nullptr);
    parser->sink = &newSink;
    outExpr = parser->ParseExpression(exprLevel);
    parser->sink = oldSink;
    parser->isRecovering = isRecovering;
    if (outExpr && newSink.getErrorCount() == 0 &&
        isValidFollowToken(parser->tokenReader.peekTokenType()))
    {
        return true;
    }
    parser->tokenReader.setCursor(cursor);
    return false;
}

struct LambdaModifiers
{
    bool isValid = false;
    bool isMutating = false;
    bool isDifferentiable = false;
};

/// Recognizes the tokens between a lambda parameter list and its body.
///
/// `!` and `~` are temporary spellings for mutating and differentiable lambdas, respectively.
/// Keeping those spellings in this helper means selecting the permanent syntax will not affect the
/// AST or semantic implementation.
static LambdaModifiers peekLambdaModifiers(TokenReader tokenReader)
{
    LambdaModifiers result;
    for (;;)
    {
        switch (tokenReader.peekTokenType())
        {
        case TokenType::OpNot:
            if (result.isMutating)
                return {};
            result.isMutating = true;
            tokenReader.advanceToken();
            break;
        case TokenType::OpBitNot:
            if (result.isDifferentiable)
                return {};
            result.isDifferentiable = true;
            tokenReader.advanceToken();
            break;
        case TokenType::DoubleRightArrow:
            result.isValid = true;
            return result;
        default:
            return {};
        }
    }
}

/// Parse a lambda's parameter clause from `(` through `)`.
///
/// Creates and enters the parameter scope of `lambdaExpr`, then adds each declaration to it.
/// The scope stays active while `parseLambdaExpr` parses the body so the parameters are visible.
/// `parseLambdaExpr` pops that scope after parsing the body.
static void parseLambdaExprParamsClause(Parser* parser, LambdaExpr* lambdaExpr)
{
    parser->ReadToken(TokenType::LParent);

    // A parameter initializer can contain a comparison, as in `(bool b = x > y) => b`.
    // Because `)` closes the parameter clause, we reset `genericDepth` while parsing it.
    // The guard restores the enclosing depth before the caller parses the lambda body.
    ScopedGenericDepthReset genericDepthScope(parser);

    lambdaExpr->paramScopeDecl = parser->astBuilder->create<ScopeDecl>();
    parser->pushScopeAndSetParent(lambdaExpr->paramScopeDecl);

    // Checking for `)` before each parameter lets the clause end even if it is empty or has a
    // trailing comma.
    while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
    {
        AddMember(lambdaExpr->paramScopeDecl, parser->ParseParameter());
        if (AdvanceIf(parser, TokenType::RParent))
            break;
        parser->ReadToken(TokenType::Comma);
    }
}

/// Parse a lambda expression with its parameters in scope throughout the body.
static Expr* parseLambdaExpr(Parser* parser)
{
    auto lambdaExpr = parser->astBuilder->create<LambdaExpr>();
    parseLambdaExprParamsClause(parser, lambdaExpr);
    parser->FillPosition(lambdaExpr);
    auto lambdaModifiers = peekLambdaModifiers(parser->tokenReader);
    SLANG_ASSERT(lambdaModifiers.isValid);
    while (!parser->LookAheadToken(TokenType::DoubleRightArrow))
    {
        auto modifierToken = parser->ReadToken();
        if (modifierToken.getTypeTag() == TokenType::OpNot)
            lambdaExpr->mutatingLoc = modifierToken.getLoc();
        else
        {
            SLANG_ASSERT(modifierToken.getTypeTag() == TokenType::OpBitNot);
            lambdaExpr->differentiableLoc = modifierToken.getLoc();
        }
    }
    parser->ReadToken(TokenType::DoubleRightArrow);
    if (parser->LookAheadToken(TokenType::LBrace))
    {
        // We reset the depth while parsing a braced body because a generic application
        // containing the lambda can close only after `}`.
        ScopedGenericDepthReset genericDepthScope(parser);
        // The semantic checker visits the parsed body to infer the return type and
        // discover captures. The condition probes inspect the syntax around the
        // lambda and discard their ASTs, so they can skip over its statements.
        lambdaExpr->bodyStmt =
            parser->shouldDeferLambdaBodies ? parseOptBody(parser) : parser->parseBlockStatement();
    }
    else
    {
        auto returnStmt = parser->astBuilder->create<ReturnStmt>();
        parser->FillPosition(returnStmt);
        returnStmt->expression = parser->ParseArgExpr();
        lambdaExpr->bodyStmt = returnStmt;
    }
    parser->PopScope();
    return lambdaExpr;
}

enum class IntegerLiteralWidthSuffix
{
    None,
    Long,
    LongLong,
    Pointer,
};

enum class IntegerLiteralUnsignedSuffix
{
    None,
    Unsigned
};

// See docs/language-reference/expressions-literal.md for the rules.
// Return the type of an integer literal, given its raw value, base,
// suffixes, and the source language. For Slang-family sources the
// suffixes and value determine the type through the ladder below; for
// GLSL the bit-pattern rule takes precedence instead. The caller must
// narrow the stored value into the returned type, which is load-bearing
// when they differ (a GLSL sign-bit pattern typed `int`). Overflow
// diagnoses through `sink`; `*outSignedMinimumIntException` is set only
// by the Slang ladder, for the `-2147483648`-style idiom whose folded
// value needs the unary-minus demotion in `parsePrefixExpr` — the GLSL
// early return below bypasses that mechanism entirely.
static BaseType _determineIntegerLiteralType(
    IntegerLiteralValue value,
    bool isDecimalBase,
    IntegerLiteralWidthSuffix widthSuffix,
    IntegerLiteralUnsignedSuffix unsignedSuffix,
    SourceLanguage sourceLanguage,
    Token* token,
    DiagnosticSink* sink,
    bool* outSignedMinimumIntException)
{
    const uint64_t rawValue = static_cast<uint64_t>(value);
    *outSignedMinimumIntException = false;

    // GLSL 4.60 section 4.1.3: an unsuffixed literal that fits in 32
    // bits is an `int` carrying the raw bit pattern, so a pattern with
    // the sign bit set denotes a negative value (`0xf1bbcdcb` is
    // -239350325), in every spelling — the condition below is
    // base-independent, matching the vendored glslang reference
    // compiler, which wraps both hex and decimal literals to `int`.
    // Only a `u`/`U` suffix selects an unsigned literal, which the
    // branch below returns for that case. GLSL defines no width
    // suffixes, so a width-suffixed literal is a Slang extension that
    // keeps the Slang ladder below. The same ladder also takes
    // literals that do not fit in 32 bits: GLSL makes those a
    // compile-time error, but we keep accepting them with the Slang
    // type rather than rejecting code that used to compile.
    // `parseIntegerLiteralExpr` narrows the stored value to the chosen
    // type, which turns the bit pattern into that negative value.
    if (sourceLanguage == SourceLanguage::GLSL && widthSuffix == IntegerLiteralWidthSuffix::None &&
        (rawValue <= UINT32_MAX))
    {
        return (unsignedSuffix == IntegerLiteralUnsignedSuffix::None) ? BaseType::Int
                                                                      : BaseType::UInt;
    }

    if (isDecimalBase)
    {
        switch (widthSuffix)
        {
        case IntegerLiteralWidthSuffix::None:
        case IntegerLiteralWidthSuffix::Long:
            if (unsignedSuffix == IntegerLiteralUnsignedSuffix::None)
            {
                if (rawValue <= INT32_MAX)
                {
                    return BaseType::Int;
                }
                else if (rawValue == static_cast<uint64_t>(INT32_MAX) + 1U)
                {
                    // This literal is eligible for demotion back to Int if
                    // prefixed by unary minus.
                    *outSignedMinimumIntException = true;
                    return BaseType::Int64;
                }
            }
            else
            {
                if (rawValue <= UINT32_MAX)
                    return BaseType::UInt;
            }

            // fall-through
        case IntegerLiteralWidthSuffix::LongLong:
            if (unsignedSuffix == IntegerLiteralUnsignedSuffix::None)
            {
                if (rawValue <= INT64_MAX)
                {
                    return BaseType::Int64;
                }
                else if (rawValue == static_cast<uint64_t>(INT64_MAX) + 1U)
                {
                    // Diagnostics is deferred to SemanticsExprVisitor, since we
                    // might still the get unary minus treatment, which is fine.
                    *outSignedMinimumIntException = true;
                }
                else if (rawValue >= (static_cast<uint64_t>(INT64_MAX) + 2U))
                {
                    // This is always overflowing.
                    sink->diagnose(
                        Diagnostics::IntegerLiteralTooLarge{.location = token->getLoc()});
                }
            }

            return BaseType::UInt64;

        case IntegerLiteralWidthSuffix::Pointer:
            if (unsignedSuffix == IntegerLiteralUnsignedSuffix::None)
            {
                if (rawValue <= INT64_MAX)
                {
                    return BaseType::IntPtr;
                }
                else if (rawValue == static_cast<uint64_t>(INT64_MAX) + 1U)
                {
                    // Diagnostics is deferred to SemanticsExprVisitor, since we
                    // might still the get unary minus treatment, which is fine.
                    *outSignedMinimumIntException = true;
                }
                else if (rawValue >= (static_cast<uint64_t>(INT64_MAX) + 2U))
                {
                    // This is always overflowing.
                    sink->diagnose(
                        Diagnostics::IntegerLiteralTooLarge{.location = token->getLoc()});
                }
            }

            return BaseType::UIntPtr;

        default:
            SLANG_ASSERT(!"Unhandled width suffix");
            break;
        }
    }
    else
    {
        switch (widthSuffix)
        {
        case IntegerLiteralWidthSuffix::None:
        case IntegerLiteralWidthSuffix::Long:
            if ((unsignedSuffix == IntegerLiteralUnsignedSuffix::None) && (rawValue <= INT32_MAX))
                return BaseType::Int;

            if (rawValue <= UINT32_MAX)
                return BaseType::UInt;

            // fall-through
        case IntegerLiteralWidthSuffix::LongLong:
            if ((unsignedSuffix == IntegerLiteralUnsignedSuffix::None) && (rawValue <= INT64_MAX))
                return BaseType::Int64;

            return BaseType::UInt64;

        case IntegerLiteralWidthSuffix::Pointer:
            return unsignedSuffix == IntegerLiteralUnsignedSuffix::None ? BaseType::IntPtr
                                                                        : BaseType::UIntPtr;

        default:
            SLANG_ASSERT(!"Unhandled width suffix");
            break;
        }
    }

    // fall-back in case asserts fall through
    return unsignedSuffix == IntegerLiteralUnsignedSuffix::None ? BaseType::Int64
                                                                : BaseType::UInt64;
}

static Expr* parseIntegerLiteralExpr(Parser* parser)
{
    IntegerLiteralExpr* constExpr = parser->astBuilder->create<IntegerLiteralExpr>();
    parser->FillPosition(constExpr);

    auto token = parser->tokenReader.advanceToken();
    constExpr->token = token;

    UnownedStringSlice suffix;
    bool isDecimalBase{};
    bool hasOverflowed{};
    IntegerLiteralWidthSuffix widthSuffix{IntegerLiteralWidthSuffix::None};
    IntegerLiteralUnsignedSuffix unsignedSuffix{IntegerLiteralUnsignedSuffix::None};

    IntegerLiteralValue value =
        getIntegerLiteralValue(token, parser->sink, &suffix, &isDecimalBase, &hasOverflowed);

    // Look at any suffix on the value
    char const* suffixCursor = suffix.begin();
    const char* const suffixEnd = suffix.end();
    bool unknownSuffix{};

    // First, parse suffix
    while (suffixCursor != suffixEnd)
    {
        const char suffixChar = *suffixCursor++;

        switch (suffixChar)
        {
        case 'l':
        case 'L':
            if (widthSuffix != IntegerLiteralWidthSuffix::None)
            {
                unknownSuffix = true; // width already specified
                break;
            }

            // check if the next char is also 'l'/'L' (case matched), then
            // the type is LongLong
            if ((suffixCursor != suffixEnd) && (*suffixCursor == suffixChar))
            {
                suffixCursor++;
                widthSuffix = IntegerLiteralWidthSuffix::LongLong;
            }
            else
            {
                widthSuffix = IntegerLiteralWidthSuffix::Long;
            }
            break;

        case 'u':
        case 'U':
            if (unsignedSuffix == IntegerLiteralUnsignedSuffix::None)
                unsignedSuffix = IntegerLiteralUnsignedSuffix::Unsigned;
            else
                unknownSuffix = true; // double 'U'
            break;

        case 'z':
        case 'Z':
            if (widthSuffix != IntegerLiteralWidthSuffix::None)
            {
                unknownSuffix = true; // width already specified
                break;
            }

            widthSuffix = IntegerLiteralWidthSuffix::Pointer;
            break;

        default:
            unknownSuffix = true;
            break;
        }
    }

    if (unknownSuffix)
    {
        parser->sink->diagnose(Diagnostics::InvalidIntegerLiteralSuffix{
            .suffix = String(suffix),
            .location = token.getLoc()});
    }

    BaseType suffixBaseType;
    bool signedMinimumIntException{false};
    if (!hasOverflowed)
    {
        suffixBaseType = _determineIntegerLiteralType(
            value,
            isDecimalBase,
            widthSuffix,
            unsignedSuffix,
            parser->getSourceLanguage(),
            &token,
            parser->sink,
            &signedMinimumIntException);
    }
    else
    {
        suffixBaseType = BaseType::UInt64;
    }

    // The stored value must fit the chosen literal type. The GLSL branch in
    // `_determineIntegerLiteralType` types some literals `int` whose raw
    // bit pattern has the sign bit set, and this narrowing is what turns
    // the pattern into the negative value. Every path of the Slang ladder
    // returns a type at least as wide as the value (the signed-minimum
    // exception paths return 64-bit types, and the `z` suffix returns
    // pointer-sized types, eight bytes on supported hosts), so for Slang
    // sources this call is a no-op. For GLSL it is load-bearing twice over:
    // the signed-minimum exception can never be set for an unsuffixed
    // 32-bit literal, so the `-2147483648` idiom reaches INT_MIN only
    // through this narrowing, the unary-minus fold in `parsePrefixExpr`,
    // and the fold-site narrowing there — removing either site breaks it.
    constExpr->value = _fixIntegerLiteral(suffixBaseType, value, &token, parser->sink);
    constExpr->suffixType = suffixBaseType;
    constExpr->signedMinimumIntException = signedMinimumIntException;

    return constExpr;
}

static Expr* parseFloatingPointLiteralExpr(Parser* parser)
{
    FloatingPointLiteralExpr* constExpr = parser->astBuilder->create<FloatingPointLiteralExpr>();
    parser->FillPosition(constExpr);

    auto token = parser->tokenReader.advanceToken();
    constExpr->token = token;

    FloatingPointLiteralType literalType{};
    bool isOutOfRange{};
    bool precisionLost{};
    UnownedStringSlice errorContent{};

    FloatingPointLiteralValue value =
        getFloatingPointLiteralValue(token, literalType, isOutOfRange, precisionLost, errorContent);

    BaseType suffixBaseType = BaseType::Float;
    bool diagnosed{};

    switch (literalType)
    {
    case FloatingPointLiteralType::Half:
        suffixBaseType = BaseType::Half;
        break;

    case FloatingPointLiteralType::Float:
        suffixBaseType = BaseType::Float;
        break;

    case FloatingPointLiteralType::Double:
        suffixBaseType = BaseType::Double;
        break;

    case FloatingPointLiteralType::BadSignificand:
        parser->sink->diagnose(Diagnostics::InvalidFloatingPointLiteralNumber{
            .number = String(errorContent),
            .location = token.getLoc()});
        diagnosed = true;
        break;

    case FloatingPointLiteralType::BadSuffix:
        parser->sink->diagnose(Diagnostics::InvalidFloatingPointLiteralSuffix{
            .suffix = String(errorContent),
            .location = token.getLoc()});
        diagnosed = true;
        break;

    default:
        SLANG_UNEXPECTED("Unhandled floating point literal type");
        break;
    }

    if (isOutOfRange && !diagnosed)
    {
        if (std::isfinite(value))
        {
            parser->sink->diagnose(Diagnostics::FloatLiteralTooSmall{
                .literal = String(token.getLogicalSpelling()),
                .type = String(BaseTypeInfo::asText(suffixBaseType)),
                .convertedValue = String(value),
                .location = token.getLoc()});
        }
        else
        {
            parser->sink->diagnose(Diagnostics::FloatLiteralUnrepresentable{
                .type = String(BaseTypeInfo::asText(suffixBaseType)),
                .literal = String(token.getLogicalSpelling()),
                .convertedValue = String(value),
                .location = token.getLoc()});
        }
        diagnosed = true;
    }

    if (precisionLost && !diagnosed)
    {
        parser->sink->diagnose(Diagnostics::FloatHexLiteralPrecisionLost{
            .literal = String(token.getLogicalSpelling()),
            .truncatedValue = StringUtil::makeMinimalHexFloat(value),
            .location = token.getLoc()});
        diagnosed = true;
    }

    constExpr->value = value;
    constExpr->suffixType = suffixBaseType;

    return constExpr;
}

static Expr* parseAtomicExpr(Parser* parser)
{
    switch (peekTokenType(parser))
    {
    default:
        // TODO: should this return an error expression instead of NULL?
        parser->diagnose(Diagnostics::SyntaxError{.location = parser->tokenReader.peekLoc()});
        return parser->astBuilder->create<IncompleteExpr>();

    // A leading `(` can start a grouped expression, a tuple, a lambda, or a cast.
    // We recognize a lambda by `=>` after the parameter clause and a simple cast by a known
    // type name alone in the parentheses. For the remaining forms, we parse the contents.
    // We check for an empty tuple or comma-separated elements while parsing those contents.
    // For a single item, we distinguish a cast from a grouped expression after reading `)`.
    case TokenType::LParent:
        {
            // Disambiguate between a lambda expression and other cases.
            auto tokenReader = parser->tokenReader;
            SkipBalancedToken(&tokenReader);
            if (peekLambdaModifiers(tokenReader).isValid)
            {
                return parseLambdaExpr(parser);
            }

            Token openParen = parser->ReadToken(TokenType::LParent);

            // A single known type name in `()` identifies a cast.
            if (peekTypeName(parser) && parser->LookAheadToken(TokenType::RParent, 1))
            {
                // Get the identifier for the type
                const Token typeToken = advanceToken(parser);
                // Consume the closing `)`
                parser->ReadToken(TokenType::RParent);

                auto varExpr = parser->astBuilder->create<VarExpr>();
                varExpr->scope = parser->currentScope;
                varExpr->loc = typeToken.getLoc();
                varExpr->name = typeToken.getName();

                TypeCastExpr* tcexpr = parser->astBuilder->create<ExplicitCastExpr>();
                tcexpr->loc = openParen.getLoc();

                tcexpr->functionExpr = varExpr;
                tcexpr->arguments.add(parsePrefixExpr(parser));

                return tcexpr;
            }

            // In `F<(a > b)>`, the parentheses must close before `>` can end the generic
            // argument list. We reset `genericDepth` for the block that parses the contents of
            // `()`, so `GetOpLevel` gives the first `>` comparison precedence.
            Expr* base = nullptr;
            {
                ScopedGenericDepthReset genericDepthScope(parser);

                if (parser->LookAheadToken(TokenType::RParent))
                {
                    if (parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2026)
                    {
                        // We support empty parentheses `()` as a valid expression to construct an
                        // empty tuple in Slang 2026.
                        base = parser->astBuilder->create<TupleExpr>();
                        base->loc = openParen.getLoc();
                    }
                    else
                    {
                        // We don't support empty parentheses `()` as a valid expression prior to
                        // Slang 2026.
                        parser->diagnose(Diagnostics::InvalidEmptyParenthesisExpr{
                            .location = openParen.getLoc()});
                        base = parser->astBuilder->create<IncompleteExpr>();
                        base->type = parser->astBuilder->getErrorType();
                    }
                }
                else
                {
                    // When language version is 2026 or later, we no longer parse comma as a
                    // C/C++-style comma operator when it is inside a paranthesis,
                    // but rather as a tuple element separator.
                    //
                    Precedence exprLevel = Precedence::Comma;
                    if (parser->getSourceLanguage() == SourceLanguage::Slang &&
                        parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2026)
                    {
                        // Setting exprLevel to Assignment here will allow the following
                        // tryParseExpression call to parse the expression until the next `)` or
                        // `,`, instead of consuming any ',' as a comma operator.
                        exprLevel = Precedence::Assignment;
                    }
                    auto isValidFollowToken = [=](TokenType tokenType)
                    {
                        if (tokenType == TokenType::RParent)
                            return true;
                        if (exprLevel == Precedence::Assignment && tokenType == TokenType::Comma)
                            return true;
                        return false;
                    };
                    // A cast type such as `Scope::Type` can also parse as an expression.
                    // We accept the expression probe if it reaches `)` or a tuple separator
                    // without errors. Otherwise, the probe rewinds so we can parse a type,
                    // as in `(row_major float2x2) value`.
                    if (!tryParseExpression(parser, base, exprLevel, isValidFollowToken))
                    {
                        base = parser->ParseType();
                    }
                }

                if (parser->LookAheadToken(TokenType::Comma))
                {
                    // We have a comma, so we are not done yet.
                    // If we reach here, the language version must be 2026 or later,
                    // where we allow (a,b,c,...) syntax as a tuple, otherwise we would have
                    // parsed it into `base`.
                    //
                    List<Expr*> elementExprs;
                    elementExprs.add(base);
                    while (AdvanceIf(parser, TokenType::Comma))
                    {
                        if (parser->LookAheadToken(TokenType::RParent))
                            break;
                        auto elementExpr = parser->ParseArgExpr();
                        elementExprs.add(elementExpr);
                    }
                    parser->ReadToken(TokenType::RParent);
                    TupleExpr* tupleExpr = parser->astBuilder->create<TupleExpr>();
                    tupleExpr->loc = openParen.getLoc();
                    tupleExpr->elements = _Move(elementExprs);
                    return tupleExpr;
                }
                parser->ReadToken(TokenType::RParent);
            }

            // `_isCast` uses the parsed contents and the token after `)` to recognize a cast.
            // The cast operand begins outside the parentheses. The guard has restored the
            // generic depth of the enclosing expression before we parse the operand.
            if (_isCast(parser, base))
            {
                TypeCastExpr* tcexpr = parser->astBuilder->create<ExplicitCastExpr>();
                tcexpr->loc = openParen.getLoc();

                tcexpr->functionExpr = base;
                tcexpr->arguments.add(parsePrefixExpr(parser));
                return tcexpr;
            }

            ParenExpr* parenExpr = parser->astBuilder->create<ParenExpr>();
            parenExpr->loc = openParen.getLoc();
            parenExpr->base = base;
            return parenExpr;
        }

    // An initializer list `{ expr, ... }`
    case TokenType::LBrace:
        {
            InitializerListExpr* initExpr = parser->astBuilder->create<InitializerListExpr>();
            parser->FillPosition(initExpr);

            // Initializer list
            parser->ReadToken(TokenType::LBrace);
            ScopedGenericDepthReset genericDepthScope(parser);

            List<Expr*> exprs;

            for (;;)
            {
                if (AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces))
                    break;

                auto expr = parser->ParseArgExpr();
                if (expr)
                {
                    initExpr->args.add(expr);
                }

                if (AdvanceIfMatch(parser, MatchedTokenType::CurlyBraces))
                    break;

                parser->ReadToken(TokenType::Comma);
            }

            return initExpr;
        }

    case TokenType::IntegerLiteral:
        return parseIntegerLiteralExpr(parser);

    case TokenType::FloatingPointLiteral:
        return parseFloatingPointLiteralExpr(parser);

    case TokenType::StringLiteral:
        {
            StringLiteralExpr* constExpr = parser->astBuilder->create<StringLiteralExpr>();
            auto token = parser->tokenReader.advanceToken();
            constExpr->token = token;
            parser->FillPosition(constExpr);

            if (!parser->LookAheadToken(TokenType::StringLiteral))
            {
                // Easy/common case: a single string
                constExpr->value = getStringLiteralTokenValue(token, parser->sink);
            }
            else
            {
                StringBuilder sb;
                sb << getStringLiteralTokenValue(token, parser->sink);
                while (parser->LookAheadToken(TokenType::StringLiteral))
                {
                    token = parser->tokenReader.advanceToken();
                    sb << getStringLiteralTokenValue(token, parser->sink);
                }
                constExpr->value = sb.produceString();
            }

            return constExpr;
        }

    case TokenType::CharLiteral:
        {
            IntegerLiteralExpr* constExpr = parser->astBuilder->create<IntegerLiteralExpr>();
            parser->FillPosition(constExpr);

            auto token = parser->tokenReader.advanceToken();
            constExpr->token = token;

            IntegerLiteralValue value = getCharLiteralValue(token, parser->sink);
            constExpr->value = value;
            constExpr->suffixType = BaseType::UInt;
            return constExpr;
        }

    case TokenType::CompletionRequest:
        {
            VarExpr* varExpr = parser->astBuilder->create<VarExpr>();
            varExpr->scope = parser->currentScope;
            parser->FillPosition(varExpr);
            auto nameAndLoc = NameLoc(peekToken(parser));
            varExpr->name = nameAndLoc.name;
            parser->hasSeenCompletionToken = true;
            // Don't consume the token, instead we skip directly.
            parser->ReadToken(TokenType::Identifier);
            return varExpr;
        }
    case TokenType::Scope:
        {
            parser->ReadToken(TokenType::Scope);
            VarExpr* varExpr = parser->astBuilder->create<VarExpr>();
            varExpr->scope = parser->currentScope;
            while (varExpr->scope && !as<ModuleDecl>(varExpr->scope->containerDecl))
                varExpr->scope = varExpr->scope->parent;
            parser->FillPosition(varExpr);

            auto nameToken = peekToken(parser);
            auto nameAndLoc = NameLoc(nameToken);
            varExpr->name = nameAndLoc.name;
            if (nameToken.getTypeTag() == TokenType::CompletionRequest)
            {
                parser->hasSeenCompletionToken = true;
            }
            else
            {
                parser->ReadToken(TokenType::Identifier);
                if (peekTokenType(parser) == TokenType::OpLess)
                {
                    return maybeParseGenericApp(parser, varExpr);
                }
            }
            return varExpr;
        }
    case TokenType::Identifier:
        {
            if (isHLSLTraditionalIntegerTypeSpecifierStart(parser))
            {
                return parseHLSLTraditionalIntegerTypeSpecifier(parser);
            }

            // We will perform name lookup here so that we can find syntax
            // keywords registered for use as expressions.
            Token nameToken = peekToken(parser);

            Expr* parsedExpr = nullptr;
            if (tryParseUsingSyntaxDecl<Expr>(parser, &parsedExpr))
            {
                if (!parsedExpr->loc.isValid())
                {
                    parsedExpr->loc = nameToken.getLoc();
                }
                return parsedExpr;
            }

            // Default behavior is just to create a name expression
            VarExpr* varExpr = parser->astBuilder->create<VarExpr>();
            varExpr->scope = parser->currentScope;
            parser->FillPosition(varExpr);

            auto nameAndLoc = ParseDeclName(parser);
            varExpr->name = nameAndLoc.name;

            if (peekTokenType(parser) == TokenType::OpLess)
            {
                return maybeParseGenericApp(parser, varExpr);
            }

            return varExpr;
        }
    }
}

/// Parse the argument list of a call, from `(` through `)`, into `invokeExpr`.
static void parseCallArguments(Parser* parser, InvokeExpr* invokeExpr)
{
    auto lParen = parser->ReadToken(TokenType::LParent);
    ScopedGenericDepthReset genericDepthScope(parser);
    invokeExpr->argumentDelimeterLocs.add(lParen.getLoc());
    while (!parser->tokenReader.isAtEnd())
    {
        if (!parser->LookAheadToken(TokenType::RParent))
            invokeExpr->arguments.add(parser->ParseArgExpr());
        else
        {
            break;
        }
        if (!parser->LookAheadToken(TokenType::Comma))
            break;
        auto comma = parser->ReadToken(TokenType::Comma);
        invokeExpr->argumentDelimeterLocs.add(comma.getLoc());
    }
    auto rParen = parser->ReadToken(TokenType::RParent);
    invokeExpr->argumentDelimeterLocs.add(rParen.getLoc());
}

/// Parse the postfix operators that follow `expr`, such as `.member`, `[index]` and `(args)`.
/// With `stopBeforeCall`, the result ends before the first argument list.
static Expr* parsePostfixExprSuffix(Parser* parser, Expr* expr, bool stopBeforeCall)
{
    for (;;)
    {
        auto nextTokenType = peekTokenType(parser);
        switch (nextTokenType)
        {
        default:
            return expr;

        // Postfix increment/decrement
        case TokenType::OpInc:
        case TokenType::OpDec:
            {
                OperatorExpr* postfixExpr = parser->astBuilder->create<PostfixExpr>();
                parser->FillPosition(postfixExpr);
                postfixExpr->functionExpr = parseOperator(parser);
                postfixExpr->arguments.add(expr);

                expr = postfixExpr;
            }
            break;

        // Subscript operation `a[i]`
        case TokenType::LBracket:
            {
                IndexExpr* indexExpr = parser->astBuilder->create<IndexExpr>();
                indexExpr->baseExpression = expr;
                parser->FillPosition(indexExpr);
                auto lBracket = parser->ReadToken(TokenType::LBracket);
                ScopedGenericDepthReset genericDepthScope(parser);
                indexExpr->argumentDelimeterLocs.add(lBracket.getLoc());
                while (!parser->tokenReader.isAtEnd())
                {
                    if (!parser->LookAheadToken(TokenType::RBracket))
                        indexExpr->indexExprs.add(parser->ParseArgExpr());
                    else
                    {
                        break;
                    }
                    if (!parser->LookAheadToken(TokenType::Comma))
                        break;
                    auto comma = parser->ReadToken(TokenType::Comma);
                    indexExpr->argumentDelimeterLocs.add(comma.getLoc());
                }
                auto rBracket = parser->ReadToken(TokenType::RBracket);
                indexExpr->argumentDelimeterLocs.add(rBracket.getLoc());
                expr = indexExpr;
            }
            break;

        // Call operation `f(x)`
        case TokenType::LParent:
            {
                if (stopBeforeCall)
                    return expr;

                InvokeExpr* invokeExpr = parser->astBuilder->create<InvokeExpr>();
                invokeExpr->functionExpr = expr;
                parser->FillPosition(invokeExpr);
                parseCallArguments(parser, invokeExpr);
                expr = invokeExpr;
            }
            break;

        // Scope access `x::m`
        case TokenType::Scope:
            {
                StaticMemberExpr* staticMemberExpr = parser->astBuilder->create<StaticMemberExpr>();

                // TODO(tfoley): why would a member expression need this?
                staticMemberExpr->scope = parser->currentScope;
                staticMemberExpr->memberOperatorLoc = parser->tokenReader.peekLoc();
                staticMemberExpr->baseExpression = expr;
                parser->ReadToken(TokenType::Scope);
                parser->FillPosition(staticMemberExpr);
                staticMemberExpr->name = ParseStaticMemberName(parser).name;

                if (peekTokenType(parser) == TokenType::OpLess)
                    expr = maybeParseGenericApp(parser, staticMemberExpr);
                else
                    expr = staticMemberExpr;

                break;
            }
        // Member access `x.m` or `x->m`
        case TokenType::Dot:
        case TokenType::RightArrow:
            {

                MemberExpr* memberExpr = nextTokenType == TokenType::Dot
                                             ? parser->astBuilder->create<MemberExpr>()
                                             : parser->astBuilder->create<DerefMemberExpr>();

                // TODO(tfoley): why would a member expression need this?
                memberExpr->scope = parser->currentScope;
                memberExpr->memberOperatorLoc = parser->tokenReader.peekLoc();
                memberExpr->baseExpression = expr;
                parser->ReadToken(nextTokenType);
                parser->FillPosition(memberExpr);
                memberExpr->name = ParseDeclName(parser).name;

                if (peekTokenType(parser) == TokenType::OpLess)
                    expr = maybeParseGenericApp(parser, memberExpr);
                else
                    expr = memberExpr;
            }
            break;
        case TokenType::OpMul:
            {
                // We may have a pointer type expr, e.g. T*, or the `*` is a mul operator.
                // We can easily disambiguate by looking ahead of `*`, if the token after it
                // is `,`, `>`, `)` or `>>`, then it must be a type postfix.
                auto lookahead = peekTokenType(parser, 1);
                switch (lookahead)
                {
                case TokenType::Comma:
                case TokenType::RParent:
                case TokenType::OpGreater:
                case TokenType::OpRsh:
                case TokenType::Colon:
                case TokenType::Semicolon:
                case TokenType::LBracket:
                case TokenType::OpMul:
                case TokenType::Dot:
                    expr = parsePostfixTypeSuffix(parser, expr);
                    break;
                default:
                    return expr;
                }
            }
            break;
        }
    }
}

static Expr* parsePostfixExpr(Parser* parser)
{
    return parsePostfixExprSuffix(parser, parseAtomicExpr(parser), false);
}

static IntegerLiteralValue _foldIntegerPrefixOp(TokenType tokenType, IntegerLiteralValue value)
{
    switch (tokenType)
    {
    case TokenType::OpBitNot:
        return ~value;
    case TokenType::OpAdd:
        return value;
    case TokenType::OpSub:
#if SLANG_VC
// Disable MSVC warning: "unary minus operator applied to unsigned type, result still unsigned"
#pragma warning(push)
#pragma warning(disable : 4146)
#endif
        return -(uint64_t)value;
#if SLANG_VC
#pragma warning(pop)
#endif
    default:
        {
            SLANG_ASSERT(!"Unexpected op");
            return value;
        }
    }
}

static IRFloatingPointValue _foldFloatPrefixOp(TokenType tokenType, IRFloatingPointValue value)
{
    switch (tokenType)
    {
    case TokenType::OpAdd:
        return value;
    case TokenType::OpSub:
        return -value;
    default:
        {
            SLANG_ASSERT(!"Unexpected op");
            return value;
        }
    }
}

static Expr* parseExpandExpr(Parser* parser, SourceLoc loc);

/// Parses one HGBC operand without assigning it an opcode-specific meaning.
static std::optional<HGBCAsmOperand> parseHGBCAsmOperand(Parser* parser)
{
    if (parser->LookAheadToken("result"))
        return HGBCAsmOperand{HGBCAsmOperand::ResultMarker, parser->ReadToken()};

    if (parser->LookAheadToken(TokenType::IntegerLiteral))
    {
        const Token token = parser->ReadToken();
        const Int64 value = getIntegerLiteralValue(token, parser->sink);
        if (value < 0 || value > 0xffffffff)
            parser->diagnose(Diagnostics::HgbcOperandRange{.location = token.getLoc()});
        return HGBCAsmOperand{
            HGBCAsmOperand::Literal,
            token,
            nullptr,
            uint32_t(value),
        };
    }

    if (AdvanceIf(parser, TokenType::OpMod))
    {
        if (parser->LookAheadToken(TokenType::Identifier))
        {
            return HGBCAsmOperand{HGBCAsmOperand::Id, parser->ReadToken()};
        }
        Unexpected(parser);
        return std::nullopt;
    }

    if (AdvanceIf(parser, TokenType::DollarDollar))
    {
        Token token = parser->tokenReader.peekToken();
        Expr* typeExpr = parser->ParseType();
        return HGBCAsmOperand{HGBCAsmOperand::SlangType, token, typeExpr};
    }

    // An `&value` operand preserves the address of a source-language l-value. Consider a raw
    // byte-stream read into an `out Header`: `$value` would materialize an OpLoad, while `&value`
    // emits the existing Out/Ptr address so the HGBC instruction can write the caller's storage.
    if (AdvanceIf(parser, TokenType::OpBitAnd))
    {
        Expr* valueExpr = parsePostfixExpr(parser);
        return HGBCAsmOperand{HGBCAsmOperand::SlangValueAddr, Token{}, valueExpr};
    }

    if (AdvanceIf(parser, TokenType::Dollar))
    {
        if (parser->LookAheadToken("expand"))
        {
            SourceLoc loc = parser->ReadToken().getLoc();
            Expr* valuePackExpr = parseExpandExpr(parser, loc);
            return HGBCAsmOperand{HGBCAsmOperand::SlangValuePack, Token{}, valuePackExpr};
        }
        Expr* valueExpr = parsePostfixExpr(parser);
        return HGBCAsmOperand{HGBCAsmOperand::SlangValue, Token{}, valueExpr};
    }

    if (parser->LookAheadToken(TokenType::Identifier))
        return HGBCAsmOperand{HGBCAsmOperand::NamedValue, parser->ReadToken()};

    Unexpected(parser);
    return std::nullopt;
}

/// Parses one instruction and uses its descriptor to expand assignment sugar.
static std::optional<HGBCAsmInst> parseHGBCAsmInst(Parser* parser)
{
    HGBCAsmInst result;

    const auto resultOrOpcode = parseHGBCAsmOperand(parser);
    if (!resultOrOpcode)
        return std::nullopt;

    std::optional<HGBCAsmOperand> resultTypeOperand;
    std::optional<HGBCAsmOperand> resultOperand;
    if (AdvanceIf(parser, TokenType::Colon))
    {
        resultTypeOperand = parseHGBCAsmOperand(parser);
        if (!resultTypeOperand)
            return std::nullopt;
        parser->ReadToken(TokenType::OpAssign);
    }

    if (resultTypeOperand || AdvanceIf(parser, TokenType::OpAssign))
    {
        const auto opcode = parseHGBCAsmOperand(parser);
        if (!opcode)
            return std::nullopt;
        result.opcode = *opcode;
        resultOperand = *resultOrOpcode;
    }
    else
    {
        result.opcode = *resultOrOpcode;
    }

    HGBCOpcode opcode = HGBCOpcode::Return;
    auto opcodeName = result.opcode.token.getLogicalSpelling();
    if (result.opcode.flavor != HGBCAsmOperand::NamedValue ||
        !findHGBCOpcodeByName(opcodeName.begin(), size_t(opcodeName.getLength()), opcode))
    {
        parser->diagnose(Diagnostics::UnrecognizedHgbcOpcode{
            .opcode = opcodeName,
            .location = result.opcode.token.getLoc()});
        return std::nullopt;
    }
    result.opcode.knownValue = uint32_t(opcode);

    const HGBCOpcodeInfo* opcodeInfo = getHGBCOpcodeInfo(opcode);
    SLANG_RELEASE_ASSERT(opcodeInfo);
    if (resultOperand && opcodeInfo->resultOperandIndex < 0)
    {
        parser->diagnose(Diagnostics::HgbcInstructionWithoutResultId{
            .opcode = opcodeName,
            .location = resultOperand->token.getLoc()});
        return std::nullopt;
    }
    if (resultTypeOperand && opcodeInfo->typeOperandIndex < 0)
    {
        parser->diagnose(Diagnostics::HgbcInstructionWithoutResultTypeId{
            .opcode = opcodeName,
            .location = resultTypeOperand->token.getLoc()});
        return std::nullopt;
    }

    while (!(parser->LookAheadToken(TokenType::RBrace) ||
             parser->LookAheadToken(TokenType::Semicolon) ||
             parser->LookAheadToken(TokenType::EndOfFile)) ||
           resultTypeOperand || resultOperand)
    {
        if (resultTypeOperand && result.operands.getCount() == opcodeInfo->typeOperandIndex)
        {
            result.operands.add(*resultTypeOperand);
            resultTypeOperand.reset();
            continue;
        }
        if (resultOperand && result.operands.getCount() == opcodeInfo->resultOperandIndex)
        {
            result.operands.add(*resultOperand);
            resultOperand.reset();
            continue;
        }

        if (auto operandValue = parseHGBCAsmOperand(parser))
            result.operands.add(*operandValue);
        else
            break;
    }

    return result;
}

/// Parses a complete HGBC assembly expression with per-instruction recovery.
static Expr* parseHGBCAsmExpr(Parser* parser, SourceLoc loc)
{
    HGBCAsmExpr* asmExpr = parser->astBuilder->create<HGBCAsmExpr>();
    asmExpr->loc = loc;
    parser->ReadToken(TokenType::LBrace);
    while (!parser->tokenReader.isAtEnd())
    {
        if (parser->LookAheadToken(TokenType::RBrace))
            break;

        if (const auto inst = parseHGBCAsmInst(parser))
        {
            asmExpr->insts.add(*inst);
        }
        else
        {
            while (
                !(parser->LookAheadToken(TokenType::Semicolon) ||
                  parser->LookAheadToken(TokenType::RBrace) ||
                  parser->LookAheadToken(TokenType::EndOfFile)))
            {
                parser->ReadToken();
            }
        }

        if (parser->LookAheadToken(TokenType::RBrace))
            break;
        parser->ReadToken(TokenType::Semicolon);
    }
    parser->ReadMatchingToken(TokenType::RBrace);
    return asmExpr;
}

static std::optional<SPIRVAsmOperand> parseSPIRVAsmOperand(Parser* parser)
{
    const auto slangTypeExprOperand = [&](auto flavor)
    {
        auto tok = parser->tokenReader.peekToken();
        const auto typeExpr = parser->ParseType();
        return SPIRVAsmOperand{flavor, tok, typeExpr};
    };

    // The result marker
    if (parser->LookAheadToken("result"))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::ResultMarker, parser->ReadToken()};
    }
    // The handy __sampledType function
    if (AdvanceIf(parser, "__sampledType"))
    {
        parser->ReadToken(TokenType::LParent);
        const auto typeExpr = parser->ParseType();
        parser->ReadMatchingToken(TokenType::RParent);
        return SPIRVAsmOperand{SPIRVAsmOperand::SampledType, Token{}, typeExpr};
    }
    // The __imageType function
    if (AdvanceIf(parser, "__imageType"))
    {
        parser->ReadToken(TokenType::LParent);
        const auto typeExpr = parser->ParseExpression();
        parser->ReadMatchingToken(TokenType::RParent);
        return SPIRVAsmOperand{SPIRVAsmOperand::ImageType, Token{}, typeExpr};
    }
    if (AdvanceIf(parser, "__sampledImageType"))
    {
        parser->ReadToken(TokenType::LParent);
        const auto typeExpr = parser->ParseExpression();
        parser->ReadMatchingToken(TokenType::RParent);
        return SPIRVAsmOperand{SPIRVAsmOperand::SampledImageType, Token{}, typeExpr};
    }
    else if (AdvanceIf(parser, "__convertTexel"))
    {
        parser->ReadToken(TokenType::LParent);
        const auto texelExpr = parser->ParseExpression();
        parser->ReadMatchingToken(TokenType::RParent);
        return SPIRVAsmOperand{SPIRVAsmOperand::ConvertTexel, Token{}, texelExpr};
    }
    // The pseudo-operand for component truncation
    else if (parser->LookAheadToken("__truncate"))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::TruncateMarker, parser->ReadToken()};
    }
    // The pseudo-operand for referencing entryPoint id.
    else if (parser->LookAheadToken("__entryPoint"))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::EntryPoint, parser->ReadToken()};
    }
    else if (AdvanceIf(parser, "builtin"))
    {
        // reference to a builtin var.
        parser->ReadToken(TokenType::LParent);
        auto operand = SPIRVAsmOperand{SPIRVAsmOperand::BuiltinVar, parser->ReadToken()};
        parser->ReadToken(TokenType::Colon);
        AdvanceIf(parser, TokenType::DollarDollar);
        operand.type = parser->ParseTypeExp();
        parser->ReadToken(TokenType::RParent);
        return operand;
    }
    else if (parser->LookAheadToken("glsl450"))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::GLSL450Set, parser->ReadToken()};
    }
    else if (parser->LookAheadToken("debugPrintf"))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::NonSemanticDebugPrintfExtSet, parser->ReadToken()};
    }
    else if (AdvanceIf(parser, "__rayPayloadFromLocation"))
    {
        // reference a magic number to a layout(location) for late compiler resolution of
        // rayPayload objects
        parser->ReadToken(TokenType::LParent);
        auto operand = SPIRVAsmOperand{
            SPIRVAsmOperand::RayPayloadFromLocation,
            Token{},
            parseAtomicExpr(parser)};
        parser->ReadToken(TokenType::RParent);
        return operand;
    }
    else if (AdvanceIf(parser, "__rayAttributeFromLocation"))
    {
        // works similar to __rayPayloadFromLocation
        parser->ReadToken(TokenType::LParent);
        auto operand = SPIRVAsmOperand{
            SPIRVAsmOperand::RayAttributeFromLocation,
            Token{},
            parseAtomicExpr(parser)};
        parser->ReadToken(TokenType::RParent);
        return operand;
    }
    else if (AdvanceIf(parser, "__rayCallableFromLocation"))
    {
        // works similar to __rayPayloadFromLocation
        parser->ReadToken(TokenType::LParent);
        auto operand = SPIRVAsmOperand{
            SPIRVAsmOperand::RayCallableFromLocation,
            Token{},
            parseAtomicExpr(parser)};
        parser->ReadToken(TokenType::RParent);
        return operand;
    }
    // A regular identifier
    else if (parser->LookAheadToken(TokenType::Identifier))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::NamedValue, parser->ReadToken()};
    }
    // A literal integer
    else if (parser->LookAheadToken(TokenType::IntegerLiteral))
    {
        const auto tok = parser->ReadToken();
        const auto v = getIntegerLiteralValue(tok, parser->sink);
        if (v < 0 || v > 0xffffffff)
            parser->diagnose(Diagnostics::SpirvOperandRange{.location = tok.getLoc()});
        return SPIRVAsmOperand{SPIRVAsmOperand::Literal, tok, nullptr, {}, SpvWord(v)};
    }
    // A literal string
    else if (parser->LookAheadToken(TokenType::StringLiteral))
    {
        return SPIRVAsmOperand{SPIRVAsmOperand::Literal, parser->ReadToken()};
    }
    // A %foo id
    else if (AdvanceIf(parser, TokenType::OpMod))
    {
        if (parser->LookAheadToken(TokenType::IntegerLiteral) ||
            parser->LookAheadToken(TokenType::Identifier))
        {
            const auto idToken = parser->ReadToken();
            // A named `%id` register leaks an `OpName` into the emitted SPIR-V, so core-module
            // registers must be `__`-prefixed to read as compiler-internal
            // (shader-slang/slang#12108). Integer ids (`%6`) carry no name.
            SLANG_ASSERT(
                !parser->options.isCoreModule || idToken.getTypeTag() != TokenType::Identifier ||
                idToken.getLogicalSpelling().startsWith("__"));
            return SPIRVAsmOperand{SPIRVAsmOperand::Id, idToken};
        }
    }
    // A &foo variable reference (for the address of foo)
    else if (AdvanceIf(parser, TokenType::OpBitAnd))
    {
        Expr* expr = parsePostfixExpr(parser);
        return SPIRVAsmOperand{SPIRVAsmOperand::SlangValueAddr, Token{}, expr};
    }
    // A $foo variable
    else if (AdvanceIf(parser, TokenType::Dollar))
    {
        Expr* expr = parsePostfixExpr(parser);
        return SPIRVAsmOperand{SPIRVAsmOperand::SlangValue, Token{}, expr};
    }
    // A $$foo type
    else if (AdvanceIf(parser, TokenType::DollarDollar))
    {
        return slangTypeExprOperand(SPIRVAsmOperand::SlangType);
    }
    // A !immediateValue
    else if (AdvanceIf(parser, TokenType::OpNot))
    {
        Expr* expr = parseAtomicExpr(parser);
        return SPIRVAsmOperand{SPIRVAsmOperand::SlangImmediateValue, Token{}, expr};
    }
    Unexpected(parser);
    return std::nullopt;
}

static std::optional<SPIRVAsmInst> parseSPIRVAsmInst(Parser* parser)
{
    const auto& spirvInfo = parser->astBuilder->getGlobalSession()->spirvCoreGrammarInfo;

    SPIRVAsmInst ret;

    // We don't yet know if this is "OpFoo a b c" or "a = OpFoo b c"
    const auto resultOrOpcode = parseSPIRVAsmOperand(parser);
    if (!resultOrOpcode)
        return std::nullopt;

    // If this is the latter, "assignment", syntax then we'll fill these in
    std::optional<SPIRVAsmOperand> resultTypeOperand;
    std::optional<SPIRVAsmOperand> resultOperand;

    // If we see a colon, then this `%foo : %type = OpFoo`?
    if (AdvanceIf(parser, TokenType::Colon))
    {
        resultTypeOperand = parseSPIRVAsmOperand(parser);
        if (!resultTypeOperand)
            return std::nullopt;
        parser->ReadToken(TokenType::OpAssign);
    }

    // If we have seen a type, then insist on this syntax, otherwise allow
    // skipping this if
    if (resultTypeOperand || AdvanceIf(parser, TokenType::OpAssign))
    {
        const auto opcode = parseSPIRVAsmOperand(parser);
        if (!opcode)
            return std::nullopt;
        ret.opcode = *opcode;
        resultOperand = *resultOrOpcode;
    }
    else
    {
        ret.opcode = *resultOrOpcode;
    }

    const auto& opcodeWord = spirvInfo->opcodes.lookup(ret.opcode.token.getLogicalSpelling());
    const auto& opInfo = opcodeWord ? spirvInfo->opInfos.lookup(*opcodeWord) : std::nullopt;
    ret.opcode.knownValue = opcodeWord.value_or(SpvOpMax);

    // If we couldn't find any info, but used this assignment syntax, raise
    // an error
    if (!opInfo && resultOperand)
    {
        parser->diagnose(Diagnostics::UnrecognizedSpirvOpcode{
            .opcode = ret.opcode.token.getLogicalSpelling(),
            .location = resultOperand->token.getLoc()});
        return std::nullopt;
    }

    // If we have an explicit result operand (because this was a `x =
    // OpFoo` instruction) then diagnose if we don't know where to put it
    if (resultOperand && opInfo && opInfo->resultIdIndex == -1)
    {
        parser->diagnose(Diagnostics::SpirvInstructionWithoutResultId{
            .opcode = ret.opcode.token.getLogicalSpelling(),
            .location = resultOperand->token.getLoc()});
        return std::nullopt;
    }

    // Likewise for the type
    if (resultTypeOperand && opInfo && opInfo->resultTypeIndex == -1)
    {
        parser->diagnose(Diagnostics::SpirvInstructionWithoutResultTypeId{
            .opcode = ret.opcode.token.getLogicalSpelling(),
            .location = resultTypeOperand->token.getLoc()});
    }

    //
    // Now we've parsed the tricky preamble, grab the rest of the operands
    // At this point we can also parse bitwise or expressions
    //
    while (!(parser->LookAheadToken(TokenType::RBrace) ||
             parser->LookAheadToken(TokenType::Semicolon) ||
             parser->LookAheadToken(TokenType::EndOfFile)) ||
           resultTypeOperand || resultOperand)
    {
        // Insert the LHS result-type operand
        if (opInfo && ret.operands.getCount() == opInfo->resultTypeIndex && resultTypeOperand)
        {
            ret.operands.add(*resultTypeOperand);
            resultTypeOperand.reset();
            continue;
        }

        // Insert the LHS result operand
        if (opInfo && ret.operands.getCount() == opInfo->resultIdIndex && resultOperand)
        {
            ret.operands.add(*resultOperand);
            resultOperand.reset();
            continue;
        }

        if (opInfo && ret.operands.getCount() == opInfo->maxOperandCount)
        {
            // The SPIRV grammar says we are providing more arguments than expected operand
            // count. We will issue a warning if it is likely that the user missed a semicolon.
            // This is likely the case when the next operand starts with "Op" or is an
            // assignment in the form of %something = ....
            //
            auto token = parser->tokenReader.peekToken();
            if (token.getLogicalSpelling().startsWith("Op") ||
                token.getTypeTag() == TokenType::OpMod &&
                    (parser->LookAheadToken(TokenType::OpAssign, 2) ||
                     parser->LookAheadToken(TokenType::Colon, 2)))
            {
                parser->diagnose(Diagnostics::SpirvInstructionWithTooManyOperands{
                    .opcode = ret.opcode.token.getLogicalSpelling(),
                    .maxOperands = opInfo->maxOperandCount,
                    .location = parser->tokenReader.peekLoc()});
            }
        }

        if (auto operand = parseSPIRVAsmOperand(parser))
        {
            while (AdvanceIf(parser, TokenType::OpBitOr))
            {
                if (const auto next = parseSPIRVAsmOperand(parser))
                    operand->bitwiseOrWith.add(*next);
                else
                    return std::nullopt;
            }
            ret.operands.add(*operand);
        }
        else
        {
            break;
        }
    }

    if (ret.opcode.flavor == SPIRVAsmOperand::Flavor::NamedValue &&
        ret.opcode.knownValue == (SpvWord)SpvOpMax)
    {
        if (ret.opcode.token.getTypeTag() == TokenType::IntegerLiteral)
        {
            Int intVal = -1;
            StringUtil::parseInt(ret.opcode.token.getLogicalSpelling(), intVal);
            ret.opcode.knownValue = (SpvWord)intVal;
        }
        else
        {
            parser->diagnose(Diagnostics::UnrecognizedSpirvOpcode{
                .opcode = ret.opcode.token.getLogicalSpelling(),
                .location = ret.opcode.token.getLoc()});
            return std::nullopt;
        }
    }

    return ret;
}

static Expr* parseSPIRVAsmExpr(Parser* parser, SourceLoc loc)
{
    SPIRVAsmExpr* asmExpr = parser->astBuilder->create<SPIRVAsmExpr>();
    asmExpr->loc = loc;
    // An internal qualifier can appear between spirv_asm and its body.
    if (AdvanceIf(parser, TokenType::LBracket))
    {
        parser->ReadToken("__assumeValidResourceOperands");
        parser->ReadToken(TokenType::RBracket);
        asmExpr->assumeValidResourceOperands = true;
    }
    parser->ReadToken(TokenType::LBrace);
    ScopedGenericDepthReset genericDepthScope(parser);
    while (!parser->tokenReader.isAtEnd())
    {
        if (parser->LookAheadToken(TokenType::RBrace))
            break;
        if (const auto inst = parseSPIRVAsmInst(parser))
            asmExpr->insts.add(*inst);
        else
        {
            // Recover to the semi or brace
            while (
                !(parser->LookAheadToken(TokenType::Semicolon) ||
                  parser->LookAheadToken(TokenType::RBrace) ||
                  parser->LookAheadToken(TokenType::EndOfFile)))
                parser->ReadToken();
        }
        if (parser->LookAheadToken(TokenType::RBrace))
            break;
        parser->ReadToken(TokenType::Semicolon);
    }
    parser->ReadMatchingToken(TokenType::RBrace);

    return asmExpr;
}

static Expr* parseExpandExpr(Parser* parser, SourceLoc loc)
{
    ExpandExpr* expandExpr = parser->astBuilder->create<ExpandExpr>();
    expandExpr->loc = loc;
    expandExpr->baseExpr = parser->ParseArgExpr();
    return expandExpr;
}

static Expr* parseEachExpr(Parser* parser, SourceLoc loc)
{
    EachExpr* eachExpr = parser->astBuilder->create<EachExpr>();
    eachExpr->loc = loc;
    eachExpr->baseExpr = parsePostfixExpr(parser);
    return eachExpr;
}

/// Parse a `new` expression whose `new` keyword, at `loc`, has already been consumed.
static Expr* parseNewExpr(Parser* parser, SourceLoc loc)
{
    NewExpr* newExpr = parser->astBuilder->create<NewExpr>();
    newExpr->loc = loc;

    // The callee ends before the first argument list, which holds the constructor arguments.
    // In `new Guard(4).getId()`, the callee is `Guard`, and the caller applies `.getId()` to
    // the new object.
    newExpr->functionExpr = parsePostfixExprSuffix(parser, parseAtomicExpr(parser), true);
    if (parser->LookAheadToken(TokenType::LParent))
    {
        parseCallArguments(parser, newExpr);
    }
    else if (!as<VarExpr>(newExpr->functionExpr) && !as<GenericAppExpr>(newExpr->functionExpr))
    {
        parser->diagnose(Diagnostics::SyntaxError{.location = newExpr->loc});
        newExpr->functionExpr = parser->astBuilder->create<IncompleteExpr>();
    }
    return newExpr;
}

// Check if a specific contextual keyword is available and not shadowed by user-defined decls.
static bool isKeywordAvailable(Parser* parser, const char* keyword)
{
    if (!parser->semanticsVisitor || !parser->currentLookupScope)
        return true;
    if (lookUp(
            parser->astBuilder,
            parser->semanticsVisitor,
            parser->semanticsVisitor->getName(keyword),
            parser->currentLookupScope)
            .isValid())
        return false;
    return true;
}

// Advance the token reader if the next token is a keyword and the keyword is not shadowed.
static bool advanceIfAvailableKeyword(Parser* parser, const char* keyword)
{
    if (parser->LookAheadToken(keyword) && isKeywordAvailable(parser, keyword))
    {
        parser->ReadToken();
        return true;
    }
    return false;
}

static Expr* parsePrefixExpr(Parser* parser)
{
    auto tokenType = peekTokenType(parser);
    switch (tokenType)
    {
    case TokenType::Identifier:
        {
            auto tokenLoc = peekToken(parser).getLoc();
            if (AdvanceIf(parser, "new"))
            {
                return parsePostfixExprSuffix(parser, parseNewExpr(parser, tokenLoc), false);
            }
            else if (AdvanceIf(parser, "hgbc_asm"))
            {
                return parseHGBCAsmExpr(parser, tokenLoc);
            }
            else if (AdvanceIf(parser, "spirv_asm"))
            {
                return parseSPIRVAsmExpr(parser, tokenLoc);
            }
            else if (advanceIfAvailableKeyword(parser, "expand"))
            {
                return parseExpandExpr(parser, tokenLoc);
            }
            else if (advanceIfAvailableKeyword(parser, "each"))
            {
                return parseEachExpr(parser, tokenLoc);
            }
            else if (AdvanceIf(parser, "__first"))
            {
                auto expr = as<Expr>(parseFirstExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__last"))
            {
                auto expr = as<Expr>(parseLastExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__trimFirst"))
            {
                auto expr = as<Expr>(parseTrimFirstExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__trimLast"))
            {
                auto expr = as<Expr>(parseTrimLastExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__shapeConcat"))
            {
                auto expr = as<Expr>(parseShapeConcatExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__shapePermute"))
            {
                auto expr = as<Expr>(parseShapePermuteExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__shapeSwap"))
            {
                auto expr = as<Expr>(parseShapeSwapExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            else if (AdvanceIf(parser, "__shapeReduce"))
            {
                auto expr = as<Expr>(parseShapeReduceExpr(parser, nullptr));
                if (expr && !expr->loc.isValid())
                    expr->loc = tokenLoc;
                return expr;
            }
            return parsePostfixExpr(parser);
        }
    default:
        {
            return parsePostfixExpr(parser);
        }
    case TokenType::OpNot:
    case TokenType::OpInc:
    case TokenType::OpDec:
    case TokenType::OpMul:
    case TokenType::OpBitAnd:
        {
            PrefixExpr* prefixExpr = parser->astBuilder->create<PrefixExpr>();
            parser->FillPosition(prefixExpr);
            prefixExpr->functionExpr = parseOperator(parser);

            auto arg = parsePrefixExpr(parser);

            prefixExpr->arguments.add(arg);
            return prefixExpr;
        }
    case TokenType::OpBitNot:
    case TokenType::OpAdd:
    case TokenType::OpSub:
        {
            PrefixExpr* prefixExpr = parser->astBuilder->create<PrefixExpr>();
            parser->FillPosition(prefixExpr);
            prefixExpr->functionExpr = parseOperator(parser);

            auto arg = parsePrefixExpr(parser);

            if (auto intLit = as<IntegerLiteralExpr>(arg))
            {
                IntegerLiteralExpr* newLiteral =
                    parser->astBuilder->create<IntegerLiteralExpr>(*intLit);

                // Special case handling for for minimum signed integers, e.g.,
                // (-2147483648): fix the type to fit the value.
                //
                // See docs/language-reference/expressions-literal.md for details.
                if (newLiteral->signedMinimumIntException && tokenType == TokenType::OpSub)
                {
                    if (newLiteral->value == -static_cast<int64_t>(INT_MIN))
                    {
                        newLiteral->value = INT_MIN;
                        newLiteral->suffixType = BaseType::Int;
                    }
                    else if (newLiteral->value == INT64_MIN)
                    {
                        if (newLiteral->suffixType == BaseType::UIntPtr)
                            newLiteral->suffixType = BaseType::IntPtr;
                        else
                            newLiteral->suffixType = BaseType::Int64;
                    }
                    else
                    {
                        SLANG_ASSERT(!"Unhandled exceptional case of signed minimum integers");
                    }

                    newLiteral->signedMinimumIntException = false;
                }
                else
                {
                    IntegerLiteralValue value = _foldIntegerPrefixOp(tokenType, newLiteral->value);

                    // Check if we need to diagnose the signed minimum int special case here. This
                    // won't be detected by SemanticsExprVisitor, because the literal value is no
                    // longer INT64_MIN after folding.
                    //
                    // Diagnostics are not triggered when the base type is Int64, which is a
                    // legitimate type. (Diagnostics are triggered for Uint64 and UIntPtr after
                    // signed-to-unsigned fallback.)
                    if (newLiteral->signedMinimumIntException &&
                        newLiteral->suffixType != BaseType::Int64)
                    {
                        parser->sink->diagnose(
                            Diagnostics::IntegerLiteralTooLarge{.location = intLit->loc});
                    }

                    newLiteral->signedMinimumIntException = false;

                    // Fit the folded value to the literal's type. The parser
                    // does not assign `type` to a literal, so the type
                    // recorded in `IntegerLiteralExpr::suffixType` — chosen
                    // from the suffix and value, and for GLSL from the
                    // bit-pattern rule — is the only source of the type here.
                    // For example, `~0xffffffffu` folds to 0 in `uint`.
                    newLiteral->value =
                        _fixIntegerLiteral(newLiteral->suffixType, value, nullptr, nullptr);
                }

                return newLiteral;
            }
            else if (auto floatLit = as<FloatingPointLiteralExpr>(arg))
            {
                FloatingPointLiteralExpr* newLiteral =
                    parser->astBuilder->create<FloatingPointLiteralExpr>(*floatLit);
                newLiteral->value = _foldFloatPrefixOp(tokenType, floatLit->value);
                return newLiteral;
            }

            prefixExpr->arguments.add(arg);
            return prefixExpr;
        }

        break;
    }
}

Expr* Parser::ParseLeafExpression()
{
    return parsePrefixExpr(this);
}

/// Parse an argument to an application of a generic
static Expr* _parseGenericArg(Parser* parser)
{
    // The grammar for generic arguments needs to be a superset of the
    // grammar for types and for expressions, because we do not know
    // which to expect at each argument position during parsing.
    //
    // For the most part the expression grammar is more permissive than
    // the type grammar, but types support modifiers that are not
    // (currently) allowed in pure expression contexts.
    //
    // We could in theory allow modifiers to appear in expression contexts
    // and deal with the cases where this should not be allowed downstream,
    // but doing so runs a high risk of changing the meaning of existing code
    // (notably in cases where a user might have used a variable name that
    // overlaps with a language modifier keyword).
    //
    // Instead, we will simply detect the case where modifiers appear on
    // a generic argument here, as a special case.
    //
    Modifiers modifiers = ParseModifiers(parser);
    if (modifiers.first)
    {
        // If there are any modifiers, then we know that we are actually
        // in the type case.
        //
        auto typeSpec = _parseSimpleTypeSpec(parser);
        typeSpec = _applyModifiersToTypeSpec(parser, typeSpec, modifiers);

        auto typeExpr = typeSpec.expr;

        typeExpr = parsePostfixTypeSuffix(parser, typeExpr);
        typeExpr = _parseInfixTypeExprSuffix(parser, typeExpr, false);

        return typeExpr;
    }

    return parser->ParseArgExpr();
}

Expr* parseTermFromSourceFile(
    ASTBuilder* astBuilder,
    TokenSpan const& tokens,
    DiagnosticSink* sink,
    Scope* outerScope,
    NamePool* namePool,
    SourceLanguage sourceLanguage)
{
    ParserOptions options;
    options.sourceLanguage = sourceLanguage;
    options.stage = ParsingStage::Body;
    Parser parser(astBuilder, tokens, sink, outerScope, options);
    parser.currentScope = outerScope;
    parser.namePool = namePool;
    return parser.ParseExpression();
}

Stmt* parseUnparsedStmt(
    ASTBuilder* astBuilder,
    SemanticsVisitor* semanticsVisitor,
    TranslationUnitRequest* translationUnit,
    SourceLanguage sourceLanguage,
    TokenSpan const& tokens,
    DiagnosticSink* sink,
    Scope* currentScope,
    Scope* outerScope)
{
    ParserOptions options = {};
    options.stage = ParsingStage::Body;
    options.enableEffectAnnotations = translationUnit->compileRequest->optionSet.getBoolOption(
        CompilerOptionName::EnableEffectAnnotations);
    options.sourceLanguage = sourceLanguage;
    options.isInLanguageServer =
        translationUnit->compileRequest->getLinkage()->isInLanguageServer();
    options.isCoreModule = translationUnit->compileRequest->m_isCoreModuleCode;
    options.optionSet = translationUnit->compileRequest->optionSet;

    Parser parser(astBuilder, tokens, sink, outerScope, options);
    parser.currentScope = outerScope;
    parser.namePool = translationUnit->getNamePool();
    parser.semanticsVisitor = semanticsVisitor;
    parser.currentScope = parser.currentLookupScope = currentScope;
    parser.currentModule = semanticsVisitor->getShared()->getModule()->getModuleDecl();
    return parser.parseBlockStatement();
}

// Parse a source file into an existing translation unit
void parseSourceFile(
    ASTBuilder* astBuilder,
    TranslationUnitRequest* translationUnit,
    SourceLanguage sourceLanguage,
    TokenSpan const& tokens,
    DiagnosticSink* sink,
    Scope* outerScope,
    ContainerDecl* parentDecl)
{
    ParserOptions options = {};
    options.stage = ParsingStage::Decl;
    options.enableEffectAnnotations = translationUnit->compileRequest->optionSet.getBoolOption(
        CompilerOptionName::EnableEffectAnnotations);
    options.sourceLanguage = sourceLanguage;
    options.isInLanguageServer =
        translationUnit->compileRequest->getLinkage()->isInLanguageServer();
    options.isCoreModule = translationUnit->compileRequest->m_isCoreModuleCode;
    options.optionSet = translationUnit->compileRequest->optionSet;

    Parser parser(astBuilder, tokens, sink, outerScope, options);
    parser.namePool = translationUnit->getNamePool();
    return parser.parseSourceFile(parentDecl);
}

static void addBuiltinSyntaxImpl(
    Session* session,
    Scope* scope,
    char const* nameText,
    SyntaxParseCallback callback,
    void* userData,
    SyntaxClass<NodeBase> syntaxClass)
{
    Name* name = session->getNamePool()->getName(nameText);

    ASTBuilder* globalASTBuilder = session->getGlobalASTBuilder();

    SyntaxDecl* syntaxDecl = globalASTBuilder->create<SyntaxDecl>();
    syntaxDecl->nameAndLoc = NameLoc(name);
    syntaxDecl->syntaxClass = syntaxClass;
    syntaxDecl->parseCallback = callback;
    syntaxDecl->parseUserData = userData;
    addModifier(syntaxDecl, globalASTBuilder->create<PublicModifier>());
    AddMember(scope, syntaxDecl);
}

template<typename T>
static void addBuiltinSyntax(
    Session* session,
    Scope* scope,
    char const* name,
    SyntaxParseCallback callback,
    void* userData = nullptr)
{
    addBuiltinSyntaxImpl(session, scope, name, callback, userData, getSyntaxClass<T>());
}

template<typename T>
static void addSimpleModifierSyntax(Session* session, Scope* scope, char const* name)
{
    auto syntaxClass = getSyntaxClass<T>();
    addBuiltinSyntaxImpl(
        session,
        scope,
        name,
        &parseSimpleSyntax,
        (void*)syntaxClass.classInfo,
        getSyntaxClass<T>());
}

static IROp parseIROp(Parser* parser, Token& outToken)
{
    if (AdvanceIf(parser, TokenType::OpSub))
    {
        outToken = parser->ReadToken();
        return IROp(-stringToInt(outToken.getLogicalSpelling()));
    }
    else if (parser->LookAheadToken(TokenType::IntegerLiteral))
    {
        outToken = parser->ReadToken();
        return IROp(stringToInt(outToken.getLogicalSpelling()));
    }
    else
    {
        outToken = parser->ReadToken(TokenType::Identifier);
        ;
        auto op = findIROp(outToken.getLogicalSpelling());

        if (op == kIROp_Invalid)
        {
            parser->sink->diagnose(Diagnostics::Unimplemented{
                .feature = "unknown intrinsic op",
                .location = outToken.getLoc()});
        }
        return op;
    }
}

static NodeBase* parseIntrinsicOpModifier(Parser* parser, void* /*userData*/)
{
    IntrinsicOpModifier* modifier = parser->astBuilder->create<IntrinsicOpModifier>();

    // We allow a few difference forms here:
    //
    // First, we can specify the intrinsic op `enum` value directly:
    //
    //     __intrinsic_op(<integer literal>)
    //
    // Second, we can specify the operation by name:
    //
    //     __intrinsic_op(<identifier>)
    //
    // Finally, we can leave off the specification, so that the
    // op name will be derived from the function name:
    //
    //     __intrinsic_op
    //
    if (AdvanceIf(parser, TokenType::LParent))
    {
        modifier->op = parseIROp(parser, modifier->opToken);
        parser->ReadToken(TokenType::RParent);
    }


    return modifier;
}

static NodeBase* parseTargetIntrinsicModifier(Parser* parser, void* /*userData*/)
{
    auto modifier = parser->astBuilder->create<TargetIntrinsicModifier>();
    modifier->isString = false;

    if (AdvanceIf(parser, TokenType::LParent))
    {
        modifier->targetToken = parser->ReadToken(TokenType::Identifier);

        if (AdvanceIf(parser, TokenType::Comma))
        {
            if (parser->LookAheadToken(TokenType::LParent, 1))
            {
                modifier->predicateToken = parser->ReadToken(TokenType::Identifier);
                parser->ReadToken();
                modifier->scrutinee = NameLoc(parser->ReadToken(TokenType::Identifier));
                parser->ReadToken(TokenType::RParent);
                parser->ReadToken(TokenType::Comma);
            }
            if (parser->LookAheadToken(TokenType::StringLiteral))
            {
                bool first = true;
                do
                {
                    const auto t = parser->ReadToken();
                    first ? void(first = false) : modifier->definitionString.append(" ");
                    modifier->definitionString.append(getStringLiteralTokenValue(t, parser->sink));
                    modifier->isString = true;
                } while (parser->LookAheadToken(TokenType::StringLiteral));
            }
            else
            {
                modifier->definitionIdent = parser->ReadToken(TokenType::Identifier);
            }
        }

        parser->ReadToken(TokenType::RParent);
    }

    return modifier;
}

static NodeBase* parseSpecializedForTargetModifier(Parser* parser, void* /*userData*/)
{
    auto modifier = parser->astBuilder->create<SpecializedForTargetModifier>();
    if (AdvanceIf(parser, TokenType::LParent))
    {
        modifier->targetToken = parser->ReadToken(TokenType::Identifier);
        parser->ReadToken(TokenType::RParent);
    }
    return modifier;
}

static NodeBase* parseGLSLExtensionModifier(Parser* parser, void* /*userData*/)
{
    auto modifier = parser->astBuilder->create<RequiredGLSLExtensionModifier>();

    parser->ReadToken(TokenType::LParent);
    modifier->extensionNameToken = parser->ReadToken(TokenType::Identifier);
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

static NodeBase* parseGLSLVersionModifier(Parser* parser, void* /*userData*/)
{
    auto modifier = parser->astBuilder->create<RequiredGLSLVersionModifier>();

    parser->ReadToken(TokenType::LParent);
    modifier->versionNumberToken = parser->ReadToken(TokenType::IntegerLiteral);
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

static NodeBase* parseWGSLExtensionModifier(Parser* parser, void* /*userData*/)
{
    auto modifier = parser->astBuilder->create<RequiredWGSLExtensionModifier>();

    parser->ReadToken(TokenType::LParent);
    modifier->extensionNameToken = parser->ReadToken(TokenType::Identifier);
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

static SlangResult parseSemanticVersion(
    Parser* parser,
    Token& outToken,
    SemanticVersion& outVersion)
{
    parser->ReadToken(TokenType::LParent);
    outToken = parser->ReadToken();
    parser->ReadToken(TokenType::RParent);

    UnownedStringSlice content = outToken.getLogicalSpelling();
    // We allow specified as major.minor or as a string (in quotes)
    switch (outToken.getTypeTag())
    {
    case TokenType::FloatingPointLiteral:
        {
            break;
        }
    case TokenType::StringLiteral:
        {
            // We need to trim quotes if needed
            SLANG_ASSERT(
                content.getLength() >= 2 && content[0] == '"' &&
                content[content.getLength() - 1] == '"');
            content = UnownedStringSlice(content.begin() + 1, content.end() - 1);
            break;
        }
    default:
        {
            return SLANG_FAIL;
        }
    }
    return SemanticVersion::parse(content, outVersion);
}

static NodeBase* parseSPIRVVersionModifier(Parser* parser, void* /*userData*/)
{
    Token token;
    SemanticVersion version;
    if (SLANG_SUCCEEDED(parseSemanticVersion(parser, token, version)))
    {
        auto modifier = parser->astBuilder->create<RequiredSPIRVVersionModifier>();
        modifier->version = version;
        return modifier;
    }
    parser->sink->diagnose(Diagnostics::InvalidSpirvVersion{.location = token.getLoc()});
    return nullptr;
}

static NodeBase* parseCUDASMVersionModifier(Parser* parser, void* /*userData*/)
{
    Token token;
    SemanticVersion version;
    if (SLANG_SUCCEEDED(parseSemanticVersion(parser, token, version)))
    {
        auto modifier = parser->astBuilder->create<RequiredCUDASMVersionModifier>();
        modifier->version = version;
        return modifier;
    }
    parser->sink->diagnose(Diagnostics::InvalidCudaSmVersion{.location = token.getLoc()});
    return nullptr;
}

static NodeBase* parseSharedModifier(Parser* parser, void* /*userData*/)
{
    Modifier* modifier = nullptr;

    // In GLSL source, 'shared' = 'groupshared' and not the D3D11 effect syntax.
    if (parser->getSourceLanguage() == SourceLanguage::GLSL)
    {
        modifier = parser->astBuilder->create<HLSLGroupSharedModifier>();
    }
    else
    {
        modifier = parser->astBuilder->create<HLSLEffectSharedModifier>();
    }
    modifier->keywordName = getName(parser, "shared");
    modifier->loc = parser->tokenReader.peekLoc();
    return modifier;
}

static NodeBase* parseVolatileModifier(Parser* parser, void* /*userData*/)
{
    if ((parser->getSourceLanguage() != SourceLanguage::GLSL) &&
        (parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2026))
    {
        parser->sink->diagnose(Diagnostics::RemovedModifierUsage{
            .modifierName = "volatile",
            .message = "Suggested replacement: Atomic<T>",
            .location = parser->tokenReader.peekLoc()});
    }
    else if (
        (parser->getSourceLanguage() != SourceLanguage::GLSL) &&
        (parser->currentModule->languageVersion >= SLANG_LANGUAGE_VERSION_2025))
    {
        parser->sink->diagnose(Diagnostics::DeprecatedModifierUsage{
            .modifierName = "volatile",
            .message = "to be removed in Slang 2026. Suggested replacement: Atomic<T>",
            .location = parser->tokenReader.peekLoc()});
    }

    // note: no diagnostics before Slang version 2025

    ModifierListBuilder listBuilder;

    auto hlslMod = parser->astBuilder->create<HLSLVolatileModifier>();
    hlslMod->keywordName = getName(parser, "volatile");
    hlslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(hlslMod);

    auto glslMod = parser->astBuilder->create<GLSLVolatileModifier>();
    glslMod->keywordName = getName(parser, "volatile");
    glslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(glslMod);

    return listBuilder.getFirst();
}

static NodeBase* parseCoherentModifier(Parser* parser, void* /*userData*/)
{
    ModifierListBuilder listBuilder;

    auto glslMod = parser->astBuilder->create<GloballyCoherentModifier>();
    glslMod->keywordName = getName(parser, "coherent");
    glslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(glslMod);

    return listBuilder.getFirst();
}

static NodeBase* parseRestrictModifier(Parser* parser, void* /*userData*/)
{
    ModifierListBuilder listBuilder;

    auto glslMod = parser->astBuilder->create<GLSLRestrictModifier>();
    glslMod->keywordName = getName(parser, "restrict");
    glslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(glslMod);

    return listBuilder.getFirst();
}

static NodeBase* parseReadonlyModifier(Parser* parser, void* /*userData*/)
{
    ModifierListBuilder listBuilder;

    auto glslMod = parser->astBuilder->create<GLSLReadOnlyModifier>();
    glslMod->keywordName = getName(parser, "readonly");
    glslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(glslMod);

    return listBuilder.getFirst();
}

static NodeBase* parseWriteonlyModifier(Parser* parser, void* /*userData*/)
{
    ModifierListBuilder listBuilder;

    auto glslMod = parser->astBuilder->create<GLSLWriteOnlyModifier>();
    glslMod->keywordName = getName(parser, "writeonly");
    glslMod->loc = parser->tokenReader.peekLoc();
    listBuilder.add(glslMod);

    return listBuilder.getFirst();
}

static NodeBase* parseLayoutModifier(Parser* parser, void* /*userData*/)
{
    ModifierListBuilder listBuilder;

    GLSLLayoutLocalSizeAttribute* numThreadsAttrib = nullptr;
    GLSLLayoutDerivativeGroupQuadAttribute* derivativeGroupQuadAttrib = nullptr;
    GLSLLayoutDerivativeGroupLinearAttribute* derivativeGroupLinearAttrib = nullptr;
    GLSLLayoutEarlyFragmentTestsAttribute* earlyFragmentTestsAttrib = nullptr;
    GLSLInputAttachmentIndexLayoutAttribute* inputAttachmentIndexLayoutAttribute = nullptr;
    ImageFormat format;

    listBuilder.add(parser->astBuilder->create<GLSLLayoutModifierGroupBegin>());

    parser->ReadToken(TokenType::LParent);
    while (!AdvanceIfMatch(parser, MatchedTokenType::Parentheses))
    {
        auto nameAndLoc = expectIdentifier(parser);
        const String& nameText = nameAndLoc.name->text;

        const char localSizePrefix[] = "local_size_";

        int localSizeIndex = -1;
        if (nameText.startsWith(localSizePrefix) &&
            (nameText.getLength() == SLANG_COUNT_OF(localSizePrefix) - 1 + 1 ||
             (nameText.endsWith("_id") &&
              (nameText.getLength() == SLANG_COUNT_OF(localSizePrefix) - 1 + 4))))
        {
            char lastChar = nameText[SLANG_COUNT_OF(localSizePrefix) - 1];
            localSizeIndex = (lastChar >= 'x' && lastChar <= 'z') ? (lastChar - 'x') : -1;
        }

        if (localSizeIndex >= 0)
        {
            if (!numThreadsAttrib)
            {
                numThreadsAttrib = parser->astBuilder->create<GLSLLayoutLocalSizeAttribute>();
                numThreadsAttrib->args.setCount(3);
                for (auto& i : numThreadsAttrib->args)
                    i = nullptr;
                for (auto& b : numThreadsAttrib->axisIsSpecConstId)
                    b = false;

                // Just mark the loc and name from the first in the list
                numThreadsAttrib->keywordName = getName(parser, "numthreads");
                numThreadsAttrib->loc = nameAndLoc.loc;
            }

            if (AdvanceIf(parser, TokenType::OpAssign))
            {
                auto expr = parseAtomicExpr(parser);
                // SLANG_ASSERT(expr);
                if (!expr)
                {
                    return nullptr;
                }

                numThreadsAttrib->args[localSizeIndex] = expr;

                // We can't resolve the specialization constant declaration
                // here, because it may not even exist. IDs pointing to unnamed
                // specialization constants are allowed in GLSL.
                numThreadsAttrib->axisIsSpecConstId[localSizeIndex] = nameText.endsWith("_id");
            }
        }
        else if (nameText == "derivative_group_quadsNV")
        {
            derivativeGroupQuadAttrib =
                parser->astBuilder->create<GLSLLayoutDerivativeGroupQuadAttribute>();
        }
        else if (nameText == "derivative_group_linearNV")
        {
            derivativeGroupLinearAttrib =
                parser->astBuilder->create<GLSLLayoutDerivativeGroupLinearAttribute>();
        }
        else if (nameText == "early_fragment_tests")
        {
            earlyFragmentTestsAttrib =
                parser->astBuilder->create<GLSLLayoutEarlyFragmentTestsAttribute>();
        }
        else if (findImageFormatByName(nameText.getUnownedSlice(), &format))
        {
            auto attr = parser->astBuilder->create<FormatAttribute>();
            attr->format = format;
            listBuilder.add(attr);
        }
        else
        {
            Modifier* modifier = nullptr;

#define CASE(key, type)                                \
    if (nameText == #key)                              \
    {                                                  \
        modifier = parser->astBuilder->create<type>(); \
    }                                                  \
    else
            CASE(push_constant, PushConstantAttribute)
            CASE(shaderRecordNV, ShaderRecordAttribute)
            CASE(shaderRecordEXT, ShaderRecordAttribute)
            CASE(std140, GLSLStd140Modifier)
            CASE(std430, GLSLStd430Modifier)
            CASE(scalar, GLSLScalarModifier)
            {
                modifier = parseUncheckedGLSLLayoutAttribute(parser, nameAndLoc);
            }
            SLANG_ASSERT(modifier);
#undef CASE

            modifier->keywordName = nameAndLoc.name;
            modifier->loc = nameAndLoc.loc;

            if (as<GLSLUnparsedLayoutModifier>(modifier))
            {
                parser->diagnose(Diagnostics::UnrecognizedGlslLayoutQualifierOrRequiresAssignment{
                    .location = modifier->loc});
            }

            listBuilder.add(modifier);
        }

        if (AdvanceIf(parser, TokenType::RParent))
            break;
        parser->ReadToken(TokenType::Comma);
    }

#define CASE(key, type)                                                                         \
    if (AdvanceIf(parser, #key))                                                                \
    {                                                                                           \
        auto modifier = parser->astBuilder->create<type>();                                     \
        if (const auto locationExpr = listBuilder.find<UncheckedGLSLLocationLayoutAttribute>()) \
        {                                                                                       \
            modifier->args.add(locationExpr->args[0]);                                          \
        }                                                                                       \
        else                                                                                    \
        {                                                                                       \
            auto defaultLocationExpr = parser->astBuilder->create<IntegerLiteralExpr>();        \
            defaultLocationExpr->value = 0;                                                     \
            modifier->args.add(defaultLocationExpr);                                            \
        }                                                                                       \
        listBuilder.add(modifier);                                                              \
    }                                                                                           \
    else

    CASE(rayPayloadEXT, UncheckedGLSLRayPayloadAttribute)
    CASE(rayPayloadNV, UncheckedGLSLRayPayloadAttribute)
    CASE(rayPayloadInEXT, UncheckedGLSLRayPayloadInAttribute)
    CASE(rayPayloadInNV, UncheckedGLSLRayPayloadInAttribute)
    CASE(hitObjectAttributeNV, UncheckedGLSLHitObjectAttributesAttribute)
    CASE(callableDataEXT, UncheckedGLSLCallablePayloadAttribute)
    CASE(callableDataInEXT, UncheckedGLSLCallablePayloadAttribute) {}

#undef CASE

    if (numThreadsAttrib)
        listBuilder.add(numThreadsAttrib);
    if (derivativeGroupQuadAttrib)
        listBuilder.add(derivativeGroupQuadAttrib);
    if (derivativeGroupLinearAttrib)
        listBuilder.add(derivativeGroupLinearAttrib);
    if (earlyFragmentTestsAttrib)
        listBuilder.add(earlyFragmentTestsAttrib);
    if (inputAttachmentIndexLayoutAttribute)
        listBuilder.add(inputAttachmentIndexLayoutAttribute);

    listBuilder.add(parser->astBuilder->create<GLSLLayoutModifierGroupEnd>());

    return listBuilder.getFirst();
}

static NodeBase* parseHitAttributeEXTModifier(Parser* parser, void* /*userData*/)
{
    VulkanHitAttributesAttribute* modifier =
        parser->astBuilder->create<VulkanHitAttributesAttribute>();
    return modifier;
}

static NodeBase* parseBuiltinTypeModifier(Parser* parser, void* /*userData*/)
{
    BuiltinTypeModifier* modifier = parser->astBuilder->create<BuiltinTypeModifier>();
    parser->ReadToken(TokenType::LParent);
    modifier->tag =
        BaseType(stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

static NodeBase* parseBuiltinRequirementModifier(Parser* parser, void* /*userData*/)
{
    BuiltinRequirementModifier* modifier = parser->astBuilder->create<BuiltinRequirementModifier>();
    parser->ReadToken(TokenType::LParent);
    modifier->kind = BuiltinRequirementKind(
        stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

enum class MagicTypeModifierKind
{
    Type,
    Enum,
};

static NodeBase* parseMagicTypeModifierImpl(
    Parser* parser,
    void* /*userData*/,
    MagicTypeModifierKind kind)
{
    MagicTypeModifier* modifier = parser->astBuilder->create<MagicTypeModifier>();
    parser->ReadToken(TokenType::LParent);
    modifier->magicName = parser->ReadToken(TokenType::Identifier).getLogicalSpelling();
    if (AdvanceIf(parser, TokenType::Comma))
    {
        modifier->tag = uint32_t(
            stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
    }

    if (kind == MagicTypeModifierKind::Enum)
    {
        modifier->magicNodeType = getSyntaxClass<EnumTypeType>();
    }
    else if (
        auto syntaxClass =
            parser->astBuilder->findSyntaxClass(getName(parser, modifier->magicName)))
    {
        modifier->magicNodeType = syntaxClass;
    }
    // TODO: print diagnostic if the magic type name doesn't correspond to an actual
    // ASTNodeType.
    parser->ReadToken(TokenType::RParent);

    return modifier;
}

static NodeBase* parseMagicTypeModifier(Parser* parser, void* userData)
{
    return parseMagicTypeModifierImpl(parser, userData, MagicTypeModifierKind::Type);
}

static NodeBase* parseMagicEnumModifier(Parser* parser, void* userData)
{
    return parseMagicTypeModifierImpl(parser, userData, MagicTypeModifierKind::Enum);
}

static NodeBase* parseIntrinsicTypeModifier(Parser* parser, void* /*userData*/)
{
    IntrinsicTypeModifier* modifier = parser->astBuilder->create<IntrinsicTypeModifier>();
    parser->ReadToken(TokenType::LParent);
    modifier->irOp = parseIROp(parser, modifier->opToken);
    while (AdvanceIf(parser, TokenType::Comma))
    {
        auto operand = uint32_t(
            stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
        modifier->irOperands.add(operand);
    }
    parser->ReadToken(TokenType::RParent);

    return modifier;
}
static NodeBase* parseImplicitConversionModifier(Parser* parser, void* /*userData*/)
{
    ImplicitConversionModifier* modifier = parser->astBuilder->create<ImplicitConversionModifier>();
    BuiltinConversionKind builtinKind = kBuiltinConversion_Unknown;
    ConversionCost cost = kConversionCost_Default;
    if (AdvanceIf(parser, TokenType::LParent))
    {
        if (AdvanceIf(parser, "constraint"))
        {
            cost = kConversionCost_TypeCoercionConstraint;
            if (AdvanceIf(parser, TokenType::OpAdd))
            {
                cost = kConversionCost_TypeCoercionConstraintPlusScalarToVector;
            }
        }
        else
        {
            cost = ConversionCost(
                stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
        }
        if (AdvanceIf(parser, TokenType::Comma))
        {
            builtinKind = BuiltinConversionKind(
                stringToInt(parser->ReadToken(TokenType::IntegerLiteral).getLogicalSpelling()));
        }
        parser->ReadToken(TokenType::RParent);
    }
    modifier->cost = cost;
    modifier->builtinConversionKind = builtinKind;
    return modifier;
}

static NodeBase* parseAttributeTargetModifier(Parser* parser, void* /*userData*/)
{
    expect(parser, TokenType::LParent);
    auto syntaxClassNameAndLoc = expectIdentifier(parser);
    expect(parser, TokenType::RParent);

    auto syntaxClass = parser->astBuilder->findSyntaxClass(syntaxClassNameAndLoc.name);

    AttributeTargetModifier* modifier = parser->astBuilder->create<AttributeTargetModifier>();
    modifier->syntaxClass = syntaxClass;

    return modifier;
}

static SyntaxParseInfo _makeParseExpr(const char* keywordName, SyntaxParseCallback callback)
{
    SyntaxParseInfo entry;
    entry.classInfo = getSyntaxClass<Expr>();
    entry.keywordName = keywordName;
    entry.callback = callback;
    return entry;
}
static SyntaxParseInfo _makeParseDecl(const char* keywordName, SyntaxParseCallback callback)
{
    SyntaxParseInfo entry;
    entry.keywordName = keywordName;
    entry.callback = callback;
    entry.classInfo = getSyntaxClass<Decl>();
    return entry;
}
static SyntaxParseInfo _makeParseModifier(
    const char* keywordName,
    SyntaxClass<NodeBase> const& syntaxClass)
{
    // If we just have class info - use simple parser
    SyntaxParseInfo entry;
    entry.keywordName = keywordName;
    entry.callback = &parseSimpleSyntax;
    entry.classInfo = syntaxClass;
    return entry;
}
static SyntaxParseInfo _makeParseModifier(const char* keywordName, SyntaxParseCallback callback)
{
    SyntaxParseInfo entry;
    entry.keywordName = keywordName;
    entry.callback = callback;
    entry.classInfo = getSyntaxClass<Modifier>();
    return entry;
}

// Maps a keyword to the associated parsing function
static const SyntaxParseInfo g_parseSyntaxEntries[] = {
    // !!!!!!!!!!!!!!!!!!!! Decls !!!!!!!!!!!!!!!!!!

    _makeParseDecl("typedef", parseTypeDef),
    _makeParseDecl("associatedtype", parseAssocType),
    _makeParseDecl("__constraint", parseInterfaceConstraintDecl),
    _makeParseDecl("__associatedfunc", parseAssocFunc),
    _makeParseDecl("type_param", parseGlobalGenericTypeParamDecl),
    _makeParseDecl("cbuffer", parseHLSLCBufferDecl),
    _makeParseDecl("tbuffer", parseHLSLTBufferDecl),
    _makeParseDecl("__generic", parseGenericDecl),
    _makeParseDecl("__extension", parseExtensionDecl),
    _makeParseDecl("extension", parseExtensionDecl),
    _makeParseDecl("__func_extension", parseFuncExtensionDecl),
    _makeParseDecl("__init", parseConstructorDecl),
    _makeParseDecl("__deinit", parseDeinitDecl),
    _makeParseDecl("__subscript", parseSubscriptDecl),
    _makeParseDecl("property", parsePropertyDecl),
    _makeParseDecl("semantic", parseSemanticDecl),
    _makeParseDecl("interface", parseInterfaceDecl),
    _makeParseDecl("syntax", parseSyntaxDecl),
    _makeParseDecl("attribute_syntax", parseAttributeSyntaxDecl),
    _makeParseDecl("__import", parseImportDecl),
    _makeParseDecl("import", parseImportDecl),
    _makeParseDecl("__include", parseIncludeDecl),
    _makeParseDecl("module", parseModuleDeclarationDecl),
    _makeParseDecl("implementing", parseImplementingDecl),
    _makeParseDecl("let", parseLetDecl),
    _makeParseDecl("var", parseVarDecl),
    _makeParseDecl("func", parseFuncDecl),
    _makeParseDecl("typealias", parseTypeAliasDecl),
    _makeParseDecl("__generic_value_param", parseGlobalGenericValueParamDecl),
    _makeParseDecl("namespace", parseNamespaceDecl),
    _makeParseDecl("using", parseUsingDecl),
    _makeParseDecl("__ignored_block", parseIgnoredBlockDecl),
    _makeParseDecl("__transparent_block", parseTransparentBlockDecl),
    _makeParseDecl("__file_decl", parseFileDecl),
    _makeParseDecl("__require_capability", parseRequireCapabilityDecl),

    // !!!!!!!!!!!!!!!!!!!!!! Modifer !!!!!!!!!!!!!!!!!!!!!!

    // Add syntax for "simple" modifier keywords.
    // These are the ones that just appear as a single
    // keyword (no further tokens expected/allowed),
    // and which can be represented just by creating
    // a new AST node of the corresponding type.

    _makeParseModifier("in", getSyntaxClass<InModifier>()),
    _makeParseModifier("out", getSyntaxClass<OutModifier>()),
    _makeParseModifier("inout", getSyntaxClass<InOutModifier>()),
    _makeParseModifier("__ref", getSyntaxClass<RefModifier>()),
    _makeParseModifier("__ref_readonly", getSyntaxClass<RefReadOnlyModifier>()),
    _makeParseModifier("__ref_writeonly", getSyntaxClass<RefWriteOnlyModifier>()),
    _makeParseModifier("__borrow", getSyntaxClass<BorrowModifier>()),
    _makeParseModifier("__constref", getSyntaxClass<BorrowModifier>()),
    _makeParseModifier("const", getSyntaxClass<ConstModifier>()),
    _makeParseModifier("__builtin", getSyntaxClass<BuiltinModifier>()),
    _makeParseModifier("highp", getSyntaxClass<GLSLPrecisionModifier>()),
    _makeParseModifier("lowp", getSyntaxClass<GLSLPrecisionModifier>()),
    _makeParseModifier("mediump", getSyntaxClass<GLSLPrecisionModifier>()),

    _makeParseModifier("__global", getSyntaxClass<ActualGlobalModifier>()),

    _makeParseModifier("inline", getSyntaxClass<InlineModifier>()),
    _makeParseModifier("public", getSyntaxClass<PublicModifier>()),
    _makeParseModifier("private", getSyntaxClass<PrivateModifier>()),
    _makeParseModifier("internal", getSyntaxClass<InternalModifier>()),

    _makeParseModifier("require", getSyntaxClass<RequireModifier>()),
    _makeParseModifier("param", getSyntaxClass<ParamModifier>()),
    _makeParseModifier("extern", getSyntaxClass<ExternModifier>()),

    _makeParseModifier("dyn", getSyntaxClass<DynModifier>()),

    _makeParseModifier("row_major", getSyntaxClass<HLSLRowMajorLayoutModifier>()),
    _makeParseModifier("column_major", getSyntaxClass<HLSLColumnMajorLayoutModifier>()),

    _makeParseModifier("nointerpolation", getSyntaxClass<HLSLNoInterpolationModifier>()),
    _makeParseModifier("noperspective", getSyntaxClass<HLSLNoPerspectiveModifier>()),
    _makeParseModifier("linear", getSyntaxClass<HLSLLinearModifier>()),
    _makeParseModifier("sample", getSyntaxClass<HLSLSampleModifier>()),
    _makeParseModifier("centroid", getSyntaxClass<HLSLCentroidModifier>()),
    _makeParseModifier("precise", getSyntaxClass<PreciseModifier>()),
    _makeParseModifier("shared", parseSharedModifier),
    _makeParseModifier("groupshared", getSyntaxClass<HLSLGroupSharedModifier>()),
    _makeParseModifier("static", getSyntaxClass<HLSLStaticModifier>()),
    _makeParseModifier("uniform", getSyntaxClass<HLSLUniformModifier>()),
    _makeParseModifier("volatile", parseVolatileModifier),
    _makeParseModifier("coherent", parseCoherentModifier),
    _makeParseModifier("restrict", parseRestrictModifier),
    _makeParseModifier("readonly", parseReadonlyModifier),
    _makeParseModifier("writeonly", parseWriteonlyModifier),
    _makeParseModifier("export", getSyntaxClass<HLSLExportModifier>()),
    _makeParseModifier("dynamic_uniform", getSyntaxClass<DynamicUniformModifier>()),
    _makeParseModifier("override", getSyntaxClass<OverrideModifier>()),

    // Modifiers for geometry shader input
    _makeParseModifier("point", getSyntaxClass<HLSLPointModifier>()),
    _makeParseModifier("line", getSyntaxClass<HLSLLineModifier>()),
    _makeParseModifier("triangle", getSyntaxClass<HLSLTriangleModifier>()),
    _makeParseModifier("lineadj", getSyntaxClass<HLSLLineAdjModifier>()),
    _makeParseModifier("triangleadj", getSyntaxClass<HLSLTriangleAdjModifier>()),

    // Modifiers for mesh shader parameters
    _makeParseModifier("vertices", getSyntaxClass<HLSLVerticesModifier>()),
    _makeParseModifier("indices", getSyntaxClass<HLSLIndicesModifier>()),
    _makeParseModifier("primitives", getSyntaxClass<HLSLPrimitivesModifier>()),
    _makeParseModifier("payload", getSyntaxClass<HLSLPayloadModifier>()),

    // Modifiers for unary operator declarations
    _makeParseModifier("__prefix", getSyntaxClass<PrefixModifier>()),
    _makeParseModifier("__postfix", getSyntaxClass<PostfixModifier>()),

    // Modifier to apply to `import` that should be re-exported
    _makeParseModifier("__exported", getSyntaxClass<ExportedModifier>()),

    // Add syntax for more complex modifiers, which allow
    // or expect more tokens after the initial keyword.

    _makeParseModifier("layout", parseLayoutModifier),
    _makeParseModifier("hitAttributeEXT", parseHitAttributeEXTModifier),
    _makeParseModifier("__intrinsic_op", parseIntrinsicOpModifier),
    _makeParseModifier("__target_intrinsic", parseTargetIntrinsicModifier),
    _makeParseModifier("__specialized_for_target", parseSpecializedForTargetModifier),
    _makeParseModifier("__glsl_extension", parseGLSLExtensionModifier),
    _makeParseModifier("__glsl_version", parseGLSLVersionModifier),
    _makeParseModifier("__spirv_version", parseSPIRVVersionModifier),
    _makeParseModifier("__wgsl_extension", parseWGSLExtensionModifier),
    _makeParseModifier("__cuda_sm_version", parseCUDASMVersionModifier),

    _makeParseModifier("__builtin_type", parseBuiltinTypeModifier),
    _makeParseModifier("__builtin_requirement", parseBuiltinRequirementModifier),

    _makeParseModifier("__magic_type", parseMagicTypeModifier),
    _makeParseModifier("__magic_enum", parseMagicEnumModifier),
    _makeParseModifier("__intrinsic_type", parseIntrinsicTypeModifier),
    _makeParseModifier("__implicit_conversion", parseImplicitConversionModifier),

    _makeParseModifier("__attributeTarget", parseAttributeTargetModifier),

    // !!!!!!!!!!!!!!!!!!!!!!! Expr !!!!!!!!!!!!!!!!!!!!!!!!!!!

    _makeParseExpr("this", parseThisExpr),
    _makeParseExpr("true", parseTrueExpr),
    _makeParseExpr("false", parseFalseExpr),
    _makeParseExpr("__return_val", parseReturnValExpr),
    _makeParseExpr("nullptr", parseNullPtrExpr),
    _makeParseExpr("none", parseNoneExpr),
    _makeParseExpr("try", parseTryExpr),
    _makeParseExpr("no_diff", parseTreatAsDifferentiableExpr),
    _makeParseExpr("__fwd_diff", parseForwardDifferentiate),
    _makeParseExpr("__bwd_diff", parseBackwardDifferentiate),
    _makeParseExpr("__func_as_type", parseFuncAsTypeExpr),
    _makeParseExpr("fwd_diff", parseForwardDifferentiate),
    _makeParseExpr("bwd_diff", parseBackwardDifferentiate),
    _makeParseExpr("__apply", parseApplyForBwd),
    _makeParseExpr("__dispatch_kernel", parseDispatchKernel),
    _makeParseExpr("dispatch", parseDispatch),
    _makeParseExpr("__makeGraphicsPipeline", parseMakeGraphicsPipeline),
    _makeParseExpr("__lambda_type", parseLambdaType),
    _makeParseExpr("__setRayMiss", parseSetRayMiss),
    _makeParseExpr("__setRayHitShader", parseSetRayHitShader),
    _makeParseExpr("__setRayHitGroup", parseSetRayHitGroup),
    _makeParseExpr("__dispatchRays", parseDispatchRays),
    _makeParseExpr("sizeof", parseSizeOfExpr),
    _makeParseExpr("alignof", parseAlignOfExpr),
    _makeParseExpr("countof", parseCountOfExpr),
    _makeParseExpr("__index_of_type_in_pack", parseIndexOfTypeInPackExpr),
    _makeParseExpr("__first", parseFirstExpr),
    _makeParseExpr("__last", parseLastExpr),
    _makeParseExpr("__trimFirst", parseTrimFirstExpr),
    _makeParseExpr("__trimLast", parseTrimLastExpr),
    _makeParseExpr("__shapeConcat", parseShapeConcatExpr),
    _makeParseExpr("__shapePermute", parseShapePermuteExpr),
    _makeParseExpr("__shapeSwap", parseShapeSwapExpr),
    _makeParseExpr("__shapeReduce", parseShapeReduceExpr),
    _makeParseExpr("__packBranch", parsePackBranchTypeExpr),
    _makeParseExpr("__getAddress", parseAddressOfExpr),
    _makeParseExpr("__floatAsInt", parseFloatAsIntExpr),
};

ConstArrayView<SyntaxParseInfo> getSyntaxParseInfos()
{
    return makeConstArrayView(g_parseSyntaxEntries, SLANG_COUNT_OF(g_parseSyntaxEntries));
}

ModuleDecl* populateBaseLanguageModule(ASTBuilder* astBuilder, Scope* scope)
{
    Session* session = astBuilder->getGlobalSession();

    ModuleDecl* moduleDecl = astBuilder->create<ModuleDecl>();
    scope->containerDecl = moduleDecl;

    // Add syntax for declaration keywords
    for (const auto& info : getSyntaxParseInfos())
    {
        addBuiltinSyntaxImpl(
            session,
            scope,
            info.keywordName,
            info.callback,
            info.classInfo.getInfo(),
            info.classInfo);
    }

    return moduleDecl;
}

} // namespace Slang
