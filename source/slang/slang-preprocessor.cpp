// slang-preprocessor.cpp
#include "slang-preprocessor.h"

// This file implements a C/C++-style preprocessor. While it does not aim for 100%
// compatibility with the preprocessor for those languages, it does strive to provide
// the same semantics in most cases users will care about around macros, toking pasting, etc.
//
// Physical tokens retain their spelling and trivia throughout preprocessing.
// `LexerInputStream` exposes line endings as separate, zero-width
// `EndOfDirective` tokens so that directive handlers can stop before the next line.
// Header operands use the lexer's contextual angle-bracket header recognition; macro expansion
// transforms the remaining token stream without changing physical trivia origins.

#include "compiler-core/slang-lexer.h"
#include "core/slang-type-text-util.h"
#include "slang-compiler.h"
#include "slang-diagnostics.h"
#include "slang-rich-diagnostics.h"


namespace Slang
{

//
// PreprocessorHandler
//

// The `PreprocessorHandler` interface allows other layers of the compielr to intercept
// important events during preprocessing. The following are the default (empty) implementations
// of the callbacks.

void PreprocessorHandler::handleEndOfTranslationUnit(Preprocessor* preprocessor)
{
    SLANG_UNUSED(preprocessor);
}

void PreprocessorHandler::handleFileDependency(SourceFile* sourceFile)
{
    SLANG_UNUSED(sourceFile);
}

// In order to simplify the naming scheme, we will nest the implementaiton of the
// preprocessor under an additional namesspace, so taht we can have, e.g.,
// `MacroDefinition` instead of `PreprocessorMacroDefinition`.
//
namespace preprocessor
{

//
// Forward Declarations
//

struct MacroDefinition;
struct MacroInvocation;

//
// Utility Types
//

/// A preprocessor conditional construct that is currently active.
///
/// This type handles preprocessor conditional structures like
/// `#if` / `#elif` / `#endif`. A single top-level input file
/// will have some number of "active" conditionals at one time,
/// based on the nesting depth of those conditional structures.
///
/// Each conditional may be in a distinct state, which decides
/// whether tokens should be skipped or not.
///
struct Conditional
{
    /// A state that a preprocessor conditional can be in.
    ///
    /// The state of a conditional depends both on what directives
    /// have been encountered so far (e.g., just an `#if`, or an
    /// `#if` and then an `#else`), as well as what the value
    /// of any conditions related to those directives have been.
    ///
    enum class State
    {
        /// Indicates that this conditional construct has not yet encountered a branch with a `true`
        /// condition.
        ///
        /// The preprocessor should skip tokens, but should keep scanning and evaluating branch
        /// conditions.
        Before,

        /// Indicates that this conditional construct is nested inside the branch with a `true`
        /// condition
        ///
        /// The preprocessor should not skip tokens, and should not bother evaluating subsequent
        /// branch conditions.
        During,

        /// Indicates that this conditional has already seen the branch with a `true` condition
        ///
        /// The preprocessor should skip tokens, and should not bother evaluating subsequent branch
        /// conditions.
        After,
    };

    /// The next outer conditional in the current input file, or NULL if this is the outer-most
    /// conditional.
    Conditional* parent;

    /// The token that started the conditional (e.g., an `#if` or `#ifdef`)
    Token ifToken;

    /// The `#else` directive token, or an empty value when no `#else` has been seen.
    Token elseToken;

    /// The state of the conditional
    State state;
};

/// An environment used for mapping macro names to their definitions during preprocessing.
///
struct Environment
{
    /// The "outer" environment, to be used if lookup in this env fails
    Environment* parent = NULL;

    /// Macros defined in this environment
    Dictionary<Name*, MacroDefinition*> macros;

    /// Clean up the environment, releasing all macros allocated into it
    ~Environment();
};

//
// Input Streams
//

// A fundamental action in the preprocessor is to transform a stream of
// input tokens to produce a stream of output tokens. The term "macro expansion"
// is used to describe two inter-related transformations of this kind:
//
// * Given an invocation of a macro `M`, we can "play back" the tokens in the
//   definition of `M` to produce a stream of tokens, potentially substituting
//   in argument values for parameters, pasting tokens, etc.
//
// * Given an input stream, we can scan its tokens looking for macro invocations,
//   and upon finding them expand those invocations using the first approach
//   outlined here.
//
// In practice, the second kind of expansion needs to abstract over where it
// is reading tokens from: an input file, an existing macro invocation, etc.
// In order to support reading from streams of tokens without knowing their
// exact implementation, we will define an abstract base class for input
// streams.

/// Returns `token` with the logical context before its replacement occurrence.
static Token withLeadingFlags(Token token, TokenFlags flags)
{
    constexpr TokenFlags mask = TokenFlag::AtStartOfLine | TokenFlag::AfterWhitespace;
    return token.withFlags((token.getFlags() & ~mask) | (flags & mask));
}

/// A logical stream of tokens.
struct InputStream
{
    /// Initialize an input stream, and assocaite with a specific `preprocessor`
    InputStream(Preprocessor* preprocessor)
        : m_preprocessor(preprocessor)
    {
    }

    // The two fundamental operations that every input stream must support
    // are reading one token from the stream, and "peeking" one token into
    // the stream to see what will be read next.

    /// Read one token from the input stream
    ///
    /// At the end of the stream should return a token with `TokenType::EndOfFile`.
    ///
    virtual Token readToken() = 0;

    /// Peek at the next token in the input stream
    ///
    /// This function should return whatever `readToken()` will return next.
    ///
    /// At the end of the stream should return a token with `TokenType::EndOfFile`.
    ///
    virtual Token peekToken() = 0;

    /// Returns logical separators after the last token, once this stream is exhausted.
    ///
    /// Empty replacements can leave a separator for the next stream. Physical EOF
    /// flags and definition-ending trivia do not describe that logical separator.
    virtual TokenFlags getTrailingFlags() const { return 0; }

    // Because different implementations of this abstract base class will
    // store differnet amounts of data, we need a virtual descritor to
    // ensure that we can clean up after them.

    /// Clean up an input stream
    virtual ~InputStream() = default;

    // Based on `peekToken()` we can define a few more utility functions
    // for cases where we only care about certain details of the input.

    /// Peek the type of the next token in the input stream.
    TokenType peekTokenType() { return peekToken().getTypeTag(); }

    /// Peek the location of the next token in the input stream.
    SourceLoc peekLoc() { return peekToken().getLoc(); }

    /// Get the diagnostic sink to use for messages related to this stream
    DiagnosticSink* getSink();

    /// Returns the lexical pool selected for the preprocessing operation.
    TokenPool* getTokenPool();

    InputStream* getParent() { return m_parent; }

    void setParent(InputStream* parent) { m_parent = parent; }

    MacroInvocation* getFirstBusyMacroInvocation() { return m_firstBusyMacroInvocation; }

    virtual SourceLoc findNextLineEndImpl(SourceLoc from, UInt& lineCount) const = 0;

protected:
    /// The preprocessor that this input stream is being used by
    Preprocessor* m_preprocessor = nullptr;

    /// Parent stream in the stack of secondary input streams
    InputStream* m_parent = nullptr;

    /// Macro expansions that should be considered "busy" during expansion of this stream
    MacroInvocation* m_firstBusyMacroInvocation = nullptr;
};

// The simplest types of input streams are those that simply "play back"
// a list of tokens that was already captures. These types of streams
// are primarily used for playing back the tokens inside of a macro body.

/// An input stream that reads from a list of tokens that had already been tokenized before.
///
struct PretokenizedInputStream : InputStream
{
    typedef InputStream Super;

    /// Initialize an input stream, and assocaite with a specific `preprocessor` and list of
    /// `tokens`
    PretokenizedInputStream(Preprocessor* preprocessor, TokenReader const& tokens)
        : Super(preprocessor), m_tokenReader(tokens)
    {
    }

    // A pretokenized stream implements the key read/peek operations
    // by delegating to the underlying token reader.

    virtual Token readToken() SLANG_OVERRIDE { return m_tokenReader.readToken(); }

    virtual Token peekToken() SLANG_OVERRIDE { return m_tokenReader.peekToken(); }

    /// Replaces leading context before any tokens have been read from this stream.
    ///
    /// A nonempty substitution has no trailing separator. An empty substitution
    /// leaves `flags` for the next token, rather than retaining argument-list whitespace.
    void setSubstitutionFlags(TokenFlags flags)
    {
        if (m_tokenReader.isAtEnd())
            m_trailingFlags = flags;
        else
            m_tokenReader.replaceLookaheadToken(withLeadingFlags(peekToken(), flags));
    }

    TokenFlags getTrailingFlags() const SLANG_OVERRIDE { return m_trailingFlags; }

    virtual SourceLoc findNextLineEndImpl(SourceLoc from, UInt& lineCount) const SLANG_OVERRIDE
    {
        // Not implemented
        SLANG_UNUSED(from)
        SLANG_UNUSED(lineCount)
        return {};
    }

protected:
    /// Initialize an input stream, and assocaite with a specific `preprocessor`
    PretokenizedInputStream(Preprocessor* preprocessor)
        : Super(preprocessor)
    {
    }

    /// Reader for pre-tokenized input
    TokenReader m_tokenReader;
    /// The replacement position's context, only for a wholly empty substitution.
    TokenFlags m_trailingFlags = 0;
};

// While macro bodies are the main use case for pre-tokenized input strams,
// we also use them for a few one-off cases where the preprocessor needs to
// construct one or more tokens on the fly (e.g., when stringizing or pasting
// tokens). These streams differ in that they own the storage for the tokens
// they will play back, because they are effectively "one-shot."

/// A pre-tokenized input stream that will only be used once, and which therefore owns the memory
/// for its tokens.
struct SingleUseInputStream : PretokenizedInputStream
{
    typedef PretokenizedInputStream Super;

    SingleUseInputStream(Preprocessor* preprocessor, TokenList const& lexedTokens)
        : Super(preprocessor), m_lexedTokens(lexedTokens)
    {
        m_tokenReader = TokenReader(m_lexedTokens);
    }

    /// The token sequence and retained lexical pool used by this stream.
    TokenList m_lexedTokens;
};

// During macro expansion, or the substitution of parameters into a macro body
// we end up needing to track multiple active input streams, and this is most
// easily done by having a distinct type to represent a stack of input streams.

/// A stack of input streams, that will always read the next available token from the top-most
/// stream
///
/// An input stream stack assumes ownership of all streams pushed onto it, and will clean them
/// up when they are no longer active or when the stack gets destructed.
///
struct InputStreamStack
{
    InputStreamStack() {}

    /// Clean up after an input stream stack
    ~InputStreamStack() { popAll(); }

    /// Push an input stream onto the stack
    void push(InputStream* stream)
    {
        stream->setParent(m_top);
        m_top = stream;
    }

    /// Pop all input streams on the stack
    void popAll()
    {
        // We need to delete any input streams still on the stack.
        //
        InputStream* parent = nullptr;
        for (InputStream* s = m_top; s; s = parent)
        {
            parent = s->getParent();
            delete s;
        }
        m_top = nullptr;
        m_pendingFlags = 0;
    }

    /// Read a token from the top-most input stream with input
    ///
    /// If there is no input remaining, will return the EOF token
    /// of the bottom-most stream.
    ///
    /// At least one input stream must have been `push()`ed before
    /// it is valid to call this operation.
    ///
    Token readToken()
    {
        SLANG_ASSERT(m_top);
        for (;;)
        {
            // We always try to read from the top-most stream, and if
            // it is not at its end, then we return its next token.
            //
            auto token = m_top->readToken();
            if (token.getTypeTag() != TokenType::EndOfFile)
            {
                // We avoid reconstructing an unchanged occurrence when no flags are pending.
                if (m_pendingFlags != 0)
                {
                    token = token.withFlags(token.getFlags() | m_pendingFlags);
                    m_pendingFlags = 0;
                }
                return token;
            }

            // Only explicit logical boundaries survive an exhausted replacement.
            // Its EOF may still describe unrelated physical definition whitespace.
            m_pendingFlags |= m_top->getTrailingFlags();

            // If the top stream has run out of input we try to
            // switch to its parent, if any.
            //
            auto parent = m_top->getParent();
            if (parent)
            {
                // This stack has taken ownership of the streams,
                // and must therefore delete the top stream before
                // popping it.
                //
                delete m_top;
                m_top = parent;
                continue;
            }

            // If the top stream did *not* have a parent (meaning
            // it was also the bottom stream), then we don't try
            // to pop it and instead return its EOF token as-is.
            //
            return token;
        }
    }

    /// Peek a token from the top-most input stream with input
    ///
    /// If there is no input remaining, will return the EOF token
    /// of the bottom-most stream.
    ///
    /// At least one input stream must have been `push()`ed before
    /// it is valid to call this operation.
    ///
    Token peekToken()
    {
        // The logic here mirrors `readToken()`, but we do not
        // modify the `m_top` value or delete streams when they
        // are at their end, so that we don't disrupt any state
        // that might depend on which streams are present on
        // the stack.
        //
        // Note: One might ask why we cannot just pop input
        // streams that are at their end immediately. The basic
        // reason has to do with determining what macros were
        // "busy" when considering expanding a new one.
        // Consider:
        //
        //      #define BAD A B C BAD
        //
        //      BAD X Y Z
        //
        // When expanding the invocation of `BAD`, we will eventually
        // reach a point where the `BAD` in the expansion has been read
        // and we are considering whether to consider it as a macro
        // invocation.
        //
        // In this case it is clear that the Right Answer is that the
        // original invocation of `BAD` is still active, and thus
        // the macro is busy. To ensure that behavior, we want to
        // be able to detect that the stream representing the
        // expansion of `BAD` is still active even after we read
        // the `BAD` token.
        //
        // TODO: Consider whether we can streamline the implementaiton
        // an remove this wrinkle.
        //
        auto top = m_top;
        TokenFlags pendingFlags = m_pendingFlags;
        for (;;)
        {
            SLANG_ASSERT(top);
            auto token = top->peekToken();
            if (token.getTypeTag() != TokenType::EndOfFile)
            {
                if (pendingFlags != 0)
                    token = token.withFlags(token.getFlags() | pendingFlags);
                return token;
            }

            pendingFlags |= top->getTrailingFlags();

            auto parent = top->getParent();
            if (parent)
            {
                top = parent;
                continue;
            }

            return token;
        }
    }

    /// Return type of the token that `peekToken()` will return
    TokenType peekTokenType() { return peekToken().getTypeTag(); }

    /// Return location of the token that `peekToken()` will return
    SourceLoc peekLoc() { return peekToken().getLoc(); }

    /// Skip line delimiters to arrive at the next ordinary token.
    void skipLineDelimiters()
    {
        for (;;)
        {
            switch (peekTokenType())
            {
            default:
                return;

                // Physical whitespace remains attached to tokens as trivia. The
                // lexer stream exposes only an `EndOfDirective` sentinel.
                //
            case TokenType::EndOfDirective:
                readToken();
                break;
            }
        }
    }

    /// Get the top stream of the input stack
    InputStream* getTopStream() { return m_top; }

    /// Returns the logical trailing boundary when every stream is exhausted.
    TokenFlags getTrailingFlags() const
    {
        TokenFlags flags = m_pendingFlags;
        for (auto stream = m_top; stream; stream = stream->getParent())
            flags |= stream->getTrailingFlags();
        return flags;
    }

    SourceLoc findNextLineEnd(SourceLoc from, UInt lineCount = 1) const
    {
        auto top = m_top;
        SourceLoc res = from;
        res = top->findNextLineEndImpl(res, lineCount);
        if (lineCount > 0)
        {
            // We did not consume all the lines, but arrived at the end of the current Stream
            // For now, return none.
            // We could pop the inputStream stack and continue looking,
            // but it is an unlikely edge case.
            res = {};
        }
        return res;
    }

private:
    /// The top of the stack of input streams
    InputStream* m_top = nullptr;
    /// Separators crossed since the last ordinary token was returned.
    TokenFlags m_pendingFlags = 0;
};

// Another (relatively) simple case of an input stream is one that reads
// tokens directly from the lexer.
//
// It might seem like we could simplify things even further by always lexing
// a file into tokens first, and then using the earlier input-stream cases
// for pre-tokenized input. The main reason we don't use that strategy is
// that when dealing with preprocessor conditionals we will often want to
// suppress diagnostic messages coming from the lexer when inside of disabled
// conditional branches.
//
// TODO: We might be able to simplify the logic here by having the lexer buffer
// up the issues it diagnoses along with a list of tokens, rather than diagnose
// them directly, and then have the preprocessor or later compilation stages
// take responsibility for actually emitting those diagnostics.

/// An input stream of physical tokens and preprocessor line delimiters.
///
/// Whitespace and comments remain attached to their physical tokens as trivia.
/// A trailing newline also yields an `EndOfDirective` sentinel with no spelling.
struct LexerInputStream : InputStream
{
    typedef InputStream Super;

    LexerInputStream(Preprocessor* preprocessor, SourceView* sourceView);

    Lexer* getLexer() { return &m_lexer; }

    /// Reads the next token without lexing its successor.
    Token readToken() SLANG_OVERRIDE
    {
        // We consume the cached token without fetching its successor. Directive
        // handlers may change lexer state before the next token is requested.
        auto result = peekToken();
        m_hasLookaheadToken = false;
        return result;
    }

    /// Returns cached lookahead, or reads it using the current lexer settings.
    Token peekToken() SLANG_OVERRIDE
    {
        // We fill lookahead only on demand so that consuming a directive name
        // does not also lex its operand under the preceding lexer mode.
        if (!m_hasLookaheadToken)
        {
            m_lookaheadToken = _readTokenImpl();
            m_hasLookaheadToken = true;
        }
        return m_lookaheadToken;
    }

    virtual SourceLoc findNextLineEndImpl(SourceLoc from, UInt& lineCount) const SLANG_OVERRIDE
    {
        return m_lexer.findNextLineEnd(from, lineCount);
    }

private:
    /// Read a physical token or an end-of-directive sentinel, bypassing lookahead.
    Token _readTokenImpl()
    {
        // We expose a line ending before reading the next physical token.
        // Consider this example:
        //
        //     #if 0
        //     "unfinished
        //     #endif
        //
        // We return the delimiter after `0` before lexing the string, allowing
        // the conditional handler to suppress diagnostics in the disabled branch.
        // The newline remains trivia on the preceding physical token; the
        // `EndOfDirective` sentinel itself has no spelling.
        if (m_pendingEndOfDirective)
        {
            auto result = m_pendingEndOfDirective;
            m_pendingEndOfDirective = Token();
            return result;
        }

        // The lexer groups trailing trivia through the first explicit newline.
        // We preserve the physical cluster and remember only that line delimiter
        // for the preprocessor's next read.
        NewLineTrivia trailingNewLine;
        Token token = m_lexer.readToken(&trailingNewLine);
        if (trailingNewLine)
        {
            m_pendingEndOfDirective = getTokenPool()->createToken(
                TokenType::EndOfDirective,
                UnownedStringSlice(),
                trailingNewLine.getLoc(),
                trailingNewLine.getFlags());
        }
        return token;
    }

    /// The lexer state that will provide input
    Lexer m_lexer;

    /// The cached result of the next read, when `m_hasLookaheadToken` is true.
    Token m_lookaheadToken;

    bool m_hasLookaheadToken = false;

    /// A pending line delimiter from the preceding token's trailing trivia.
    Token m_pendingEndOfDirective;
};

// The remaining input stream cases deal with macro expansion, so it is
// probalby a good idea to discuss how macros are represented by the
// preprocessor as a first step.
//
// Note that there is an important distinction between a macro *definition*
// and a macro *invocation*, similar to how we distinguish a function definition
// from a call to that function.

/// A definition of a macro
struct MacroDefinition
{
    explicit MacroDefinition(TokenPool* tokenPool)
        : tokens(tokenPool)
    {
    }

    /// The "flavor" / type / kind of a macro definition
    enum class Flavor
    {
        /// A function-like macro (e.g., `#define INC(x) (x)++`)
        FunctionLike,

        /// An user-defiend object-like macro (e.g., `#define N 100`)
        ObjectLike,

        /// An object-like macro that is built in to the copmiler (e.g., `__LINE__`)
        BuiltinObjectLike,
    };

    // The body of a macro definition is input as a stream of tokens, but
    // when "playing back" a macro it is helpful to process those tokens
    // into a form where a lot of the semantic questions have been answered.
    //
    // We will chop up the tokens that macro up a macro definition/body into
    // distinct *ops* where each op has an *opcode* that defines how that
    // token or range of tokens behaves.

    /// Opcode for an `Op` in a macro definition
    enum class Opcode
    {
        /// A raw span of tokens from the macro body (no subsitution needed)
        ///
        /// The `index0` and `index1` fields form a begin/end pair of tokens
        RawSpan,

        /// A parameter of the macro, which should have expansion applied to it
        ///
        /// The `index0` opcode is the index of the token that named the parameter
        /// The `index1` field is the zero-based index of the chosen parameter
        ExpandedParam,

        /// A parameter of the macro, which should *not* have expansion applied to it
        ///
        /// The `index0` opcode is the index of the token that named the parameter
        /// The `index1` field is the zero-based index of the chosen parameter
        UnexpandedParam,

        /// A parameter of the macro, stringized (and not expanded)
        ///
        /// The `index0` opcode is the index of the token that named the parameter
        /// The `index1` field is the zero-based index of the chosen parameter
        StringizedParam,

        /// A paste of the last token of the preceding op and the first token of the next
        ///
        /// The `index0` opcode is the index of the `##` token
        TokenPaste,

        /// builtin expansion behavior for `__LINE__`
        BuiltinLine,

        /// builtin expansion behavior for `__FILE__`
        BuiltinFile,
    };

    /// A single op in the definition of the macro
    struct Op
    {
        /// The opcode that defines how to interpret this op
        Opcode opcode = Opcode::RawSpan;

        /// Two operands, with interpretation depending on the `opcode`
        Index index0 = 0;
        Index index1 = 0;
    };

    struct Param
    {
        NameLoc nameLoc;
        bool isVariadic = false;
    };

    /// The flavor of macro
    MacroDefinition::Flavor flavor;

    /// The name under which the macro was `#define`d
    NameLoc nameAndLoc;

    /// The tokens that make up the macro body
    TokenList tokens;

    /// List ops that describe how this macro expands
    List<Op> ops;

    /// Parameters of the macro, in case of a function-like macro
    List<Param> params;

    Name* getName() { return nameAndLoc.name; }

    SourceLoc getLoc() { return nameAndLoc.loc; }

    bool isBuiltin() { return flavor == MacroDefinition::Flavor::BuiltinObjectLike; }

    /// Is this a variadic macro?
    bool isVariadic()
    {
        // A macro is variadic if it has a last parameter and
        // that last parameter is a variadic parameter.
        //
        auto paramCount = params.getCount();
        if (paramCount == 0)
            return false;
        return params[paramCount - 1].isVariadic;
    }
};

// When a macro is invoked, we conceptually want to "play back" the ops
// that make up the macro's definition. The `MacroInvocation` type logically
// represents an invocation of a macro and handles the complexities of
// playing back its definition with things like argument substiution.

/// An invocation/call of a macro, which can provide tokens of its expansion
struct MacroInvocation : InputStream
{
    typedef InputStream Super;

    /// Creates an expansion whose first result uses the macro-name occurrence's `flags`.
    MacroInvocation(
        Preprocessor* preprocessor,
        MacroDefinition* macro,
        SourceLoc macroInvocationLoc,
        SourceLoc initiatingMacroInvocationLoc,
        TokenFlags flags = 0);

    /// Prime the input stream
    ///
    /// This operation *must* be called before the first `readToken()` or `peekToken()`
    void prime(MacroInvocation* nextBusyMacroInvocation);

    // The `readToken()` and `peekToken()` operations for a macro invocation
    // will be implemented by using one token of lookahead, which makes the
    // operations relatively simple.

    virtual Token readToken() SLANG_OVERRIDE
    {
        Token result = m_lookaheadToken;
        m_lookaheadToken = _readTokenImpl();
        return result;
    }

    virtual Token peekToken() SLANG_OVERRIDE { return m_lookaheadToken; }

    TokenFlags getTrailingFlags() const SLANG_OVERRIDE
    {
        if (!m_hasTokens)
            return m_invocationFlags;
        return m_pendingFlags | m_currentOpStreams.getTrailingFlags();
    }

    /// Is the given `macro` considered "busy" during the given macroinvocation?
    static bool isBusy(MacroDefinition* macro, MacroInvocation* duringMacroInvocation);

    Index getArgCount() { return m_args.getCount(); }

    SourceLoc getInvocationLoc() { return m_macroInvocationLoc; }

    MacroDefinition* getMacroDefinition() { return m_macro; }

    virtual SourceLoc findNextLineEndImpl(SourceLoc from, UInt& lineCount) const SLANG_OVERRIDE
    {
        // There are no actual lines inside of a macro invocation
        SLANG_UNUSED(from)
        SLANG_UNUSED(lineCount)
        return {};
    }

private:
    // Macro invocations are created as part of applying macro expansion
    // to a stream, so the `ExpansionInputStream` type takes responsibility
    // for setting up much of the state of a `MacroInvocation`.
    //
    friend struct ExpansionInputStream;

    /// The macro being expanded
    MacroDefinition* m_macro;

    /// A single argument to the macro invocation
    ///
    /// Each argument is represented as a begin/end pair of indices
    /// into the sequence of tokens that make up the macro arguments.
    ///
    struct Arg
    {
        Index beginTokenIndex = 0;
        Index endTokenIndex = 0;
    };

    /// Tokens that make up the macro arguments, in case of function-like macro expansion
    List<Token> m_argTokens;

    /// Arguments to the macro, in the case of a function-like macro expansion
    List<Arg> m_args;

    /// Additional macros that should be considered "busy" during this expansion
    MacroInvocation* m_nextBusyMacroInvocation = nullptr;

    /// Locatin of the macro invocation that led to this expansion
    SourceLoc m_macroInvocationLoc;

    /// Location of the "iniating" macro invocation in cases where multiple
    /// nested macro invocations might be in flight.
    SourceLoc m_initiatingMacroInvocationLoc;

    /// One token of lookahead
    Token m_lookaheadToken;

    /// Actually read a new token (not just using the lookahead)
    Token _readTokenImpl();

    /// Reads the next token from the current operation's stream.
    ///
    /// Pending separators are applied once to the next non-EOF token.
    Token _readCurrentOpToken()
    {
        auto token = m_currentOpStreams.readToken();
        if (!token.is<EndOfFileToken>())
        {
            if (m_pendingFlags != 0)
            {
                token = token.withFlags(token.getFlags() | m_pendingFlags);
                m_pendingFlags = 0;
            }
        }
        return token;
    }

    // In order to play back a macro definition, we will play back the ops
    // in its body one at a time. Each op may expand to a stream of zero or
    // more tokens, so we need some state to track all of that.

    /// One or more input streams representing the current "op" being expanded
    InputStreamStack m_currentOpStreams;

    /// The index into the macro's list of the current operation being played back
    Index m_macroOpIndex = 0;

    /// Initialize the input stream for the current macro op
    void _initCurrentOpStream();

    /// Get a reader for the tokens that make up the macro argument at the given `paramIndex`
    TokenReader _getArgTokens(Index paramIndex);

    /// Returns a reader over `[beginIndex, endIndex)` in `m_argTokens`.
    ///
    /// Requires `endIndex` to identify a stored delimiter or EOF. The reader uses
    /// that location for its explicit EOF and borrows the list until mutation or destruction.
    TokenReader _getArgTokenRange(Index beginIndex, Index endIndex);

    /// Push a stream onto `m_currentOpStreams` that consists of a single token
    void _pushSingleTokenStream(
        TokenType tokenType,
        SourceLoc tokenLoc,
        UnownedStringSlice const& content,
        TokenFlags flags = 0);

    /// Push a stream for a source-location builtin (`__FILE__` or `__LINE__`), with content set up
    /// by `valueBuilder`
    template<typename F>
    void _pushStreamForSourceLocBuiltin(TokenType tokenType, F const& valueBuilder);

    /// Leading context of the macro name, independent of definition-site trivia.
    TokenFlags m_invocationFlags = 0;
    /// Empty-operation separators awaiting a token read, not the token held by lookahead.
    TokenFlags m_pendingFlags = 0;
    /// Whether this invocation produces any ordinary token after initial empty operations.
    bool m_hasTokens = false;
};

// Playing back macro bodies for macro invocations is one part of the expansion process, and the
// other is scanning through a token stream and identifying macro invocations that need to be
// expanded. Rather than have one stream type try to handle both parts of the process, we use a
// distinct type to handle scanning for macro invocations.
//
// By using two distinct stream types we are able to handle intriciate details of the C/C++
// preprocessor like how the argument tokens to a macro are expanded before they are subsituted into
// the body, and then are subject to another round of macro expansion *after* substitution.

/// An input stream that applies macro expansion to another stream
struct ExpansionInputStream : InputStream
{
    typedef InputStream Super;

    /// Construct an input stream that applies macro expansion to `base`
    ExpansionInputStream(Preprocessor* preprocessor, InputStream* base)
        : Super(preprocessor), m_base(base)
    {
        m_inputStreams.push(base);
    }

    Token readToken() SLANG_OVERRIDE
    {
        // Reading a token from an expansion strema amounts to checking
        // whether the current state of the input stream marks the start
        // of a macro invocation (in which case we push the resulting
        // invocation onto the input stack), and then reading a token
        // from whatever stream is on top of the stack.

        _maybeBeginMacroInvocation();

        Token result = m_lookaheadToken;
        m_hasLookaheadToken = false;
        return result;
    }

    Token peekToken() SLANG_OVERRIDE
    {
        _maybeBeginMacroInvocation();
        return m_lookaheadToken;
    }

    /// Applies parameter-position context before the first expanded result is consumed.
    ///
    /// Prescanning happens first so leading empty macros cannot expose argument context.
    /// Trailing argument gaps are discarded; a wholly empty argument leaves only `flags`.
    void setSubstitutionFlags(TokenFlags flags)
    {
        auto token = peekToken();
        m_hasSubstitutionFlags = true;
        if (token.is<EndOfFileToken>())
            m_substitutionTrailingFlags = flags;
        else
            m_lookaheadToken = withLeadingFlags(token, flags);
    }

    TokenFlags getTrailingFlags() const SLANG_OVERRIDE
    {
        if (m_hasSubstitutionFlags)
            return m_substitutionTrailingFlags;
        return m_inputStreams.getTrailingFlags();
    }

    // The "raw" read operations on an expansion input strema bypass
    // macro expansion and just read whatever token is next in the
    // input. These are useful for the top-level input stream of
    // a file, since we often want to read unexpanded tokens for
    // preprocessor directives.

    /// Reads lookahead without expanding it or fetching its successor.
    Token readRawToken()
    {
        // The next physical token must remain unread until a directive handler
        // has had an opportunity to select lexer mode and diagnostic policy.
        Token result = peekRawToken();
        m_hasLookaheadToken = false;
        return result;
    }

    /// Returns lookahead without expanding it, fetching it only when uncached.
    Token peekRawToken()
    {
        _ensureLookaheadToken();
        return m_lookaheadToken;
    }

    TokenType peekRawTokenType() { return peekRawToken().getTypeTag(); }

    void setInitiatingMacroSourceLoc(SourceLoc loc)
    {
        m_initiatingMacroInvocationLoc = loc;
        m_isInExpansion = true;
    }

    virtual SourceLoc findNextLineEndImpl(SourceLoc from, UInt& lineCount) const SLANG_OVERRIDE
    {
        // Should not be here / not implemented
        SLANG_UNUSED(from)
        SLANG_UNUSED(lineCount)
        return {};
    }

    SourceLoc findNextLineEnd(SourceLoc from, UInt lineCount = 1) const
    {
        return m_inputStreams.findNextLineEnd(from, lineCount);
    }

private:
    /// The base stream that macro expansion is being applied to
    InputStream* m_base = nullptr;

    /// A stack of the base stream and active macro invocation in flight
    InputStreamStack m_inputStreams;

    /// Location of the "iniating" macro invocation in cases where multiple
    /// nested macro invocations might be in flight.
    SourceLoc m_initiatingMacroInvocationLoc;

    /// Whether this ExpansionStream is created in the middle of
    /// another macro expansion.
    bool m_isInExpansion = false;

    /// A token already consumed from `m_inputStreams`, when the cache is valid.
    Token m_lookaheadToken;

    bool m_hasLookaheadToken = false;
    /// Parameter substitution trims trailing argument context after prescanning.
    bool m_hasSubstitutionFlags = false;
    TokenFlags m_substitutionTrailingFlags = 0;

    /// Cache the next unexpanded token if it has not already been requested.
    void _ensureLookaheadToken()
    {
        // We retain the underlying stack after reading its token because macro
        // recursion checks need to know which invocations produced that token.
        if (!m_hasLookaheadToken)
        {
            m_lookaheadToken = _readTokenImpl();
            m_hasLookaheadToken = true;
        }
    }

    /// Read a token, bypassing lookahead
    Token _readTokenImpl()
    {
        Token token = m_inputStreams.readToken();
        return token;
    }

    /// Look at current input state and decide whether it represents a macro invocation
    void _maybeBeginMacroInvocation();

    /// Parse one argument to a macro invocation
    MacroInvocation::Arg _parseMacroArg(MacroInvocation* macroInvocation);

    /// Parse all arguments to a macro invocation
    void _parseMacroArgs(MacroDefinition* macro, MacroInvocation* macroInvocation);

    /// Push the given macro invocation into the stack of input streams
    void _pushMacroInvocation(MacroInvocation* macroInvocation);
};

// The top-level flow of the preprocessor is that it processed *input files*
// that contain both directives and ordinary tokens.
//
// Input files are a bit like token streams, but they don't fit neatly into
// the same abstraction due to all the special-case handling that directives
// and conditionals require.

/// An input file being processed by the preprocessor.
///
/// An input file manages both the expansion of lexed tokens
/// from the source file, and also state related to preprocessor
/// directives, including skipping of code due to `#if`, etc.
///
struct InputFile
{
    InputFile(Preprocessor* preprocessor, SourceView* sourceView);

    ~InputFile();

    /// Is this input file skipping tokens (because the current location is inside a disabled
    /// condition)?
    bool isSkipping();

    /// Get the inner-most conditional that is in efffect at the current location
    Conditional* getInnerMostConditional() { return m_conditional; }

    /// Push a new conditional onto the stack of conditionals in effect
    void pushConditional(Conditional* conditional)
    {
        conditional->parent = m_conditional;
        m_conditional = conditional;
    }

    /// Pop the inner-most conditional
    void popConditional()
    {
        auto conditional = m_conditional;
        SLANG_ASSERT(conditional);
        m_conditional = conditional->parent;
        delete conditional;
    }

    /// Read one token using all the expansion and directive-handling logic
    Token readToken() { return m_expansionStream->readToken(); }

    Lexer* getLexer() { return m_lexerStream->getLexer(); }

    ExpansionInputStream* getExpansionStream() { return m_expansionStream; }

    bool isIncludedFile() { return m_parent != nullptr; }

private:
    friend struct Preprocessor;

    /// The parent preprocessor
    Preprocessor* m_preprocessor = nullptr;

    /// The next outer input file
    ///
    /// E.g., if this file was `#include`d from another file, then `m_parent` would be
    /// the file with the `#include` directive.
    ///
    InputFile* m_parent = nullptr;

    /// The inner-most preprocessor conditional active for this file.
    Conditional* m_conditional = nullptr;

    /// The lexer input stream that unexpanded tokens will be read from
    LexerInputStream* m_lexerStream;

    /// An input stream that applies macro expansion to `m_lexerStream`
    ExpansionInputStream* m_expansionStream;
};

enum class PragmaWarningSpecifier
{
    Default,
    Disable,
    Error,
    Once,
    Suppress,
};

struct WarningTimeline
{
    struct Entry
    {
        PragmaWarningSpecifier specifier = {};
        SourceLoc::RawValue location = {}; // Absolute location
        // Used for the once specifier
        // -1 points to this, but not consumed
        // -2 points to this, but was consumed
        // >= 0 points to a previous once entry (sharing the payload)
        // Used for the suppress specifier to store the original SourceLoc needed to emit a warning
        union
        {
            int payload = 0;
            SourceLoc::RawValue debugLocation; // Store the raw value for trivial copy
        };

        bool operator<(Entry const& other) const { return location < other.location; }
    };
    // Sorted by location
    List<Entry> entries = {};

    const Entry* findEntry(SourceLoc::RawValue location) const
    {
        const Entry* res = nullptr;
        if (entries.getCount() && location >= entries.getFirst().location)
        {
            auto nextEntryIndex = ::std::upper_bound(
                entries.begin(),
                entries.end(),
                location,
                [](SourceLoc::RawValue const& lhs, Entry const& rhs)
                { return lhs < rhs.location; });
            res = nextEntryIndex - 1;
        }
        return res;
    }

    PragmaWarningSpecifier consumeSpecifier(SourceLoc::RawValue location)
    {
        PragmaWarningSpecifier res = PragmaWarningSpecifier::Default;
        Entry* entry = const_cast<Entry*>(findEntry(location));
        if (entry)
        {
            PragmaWarningSpecifier& spec = entry->specifier;
            res = spec;
            if (res == PragmaWarningSpecifier::Once)
            {
                int* payload = &entry->payload;
                if (*payload >= 0)
                {
                    payload = &entries[*payload].payload;
                }
                if (*payload == -1)
                {
                    res = PragmaWarningSpecifier::Default;
                    --(*payload);
                }
                else if (*payload < -1)
                {
                    res = PragmaWarningSpecifier::Disable;
                }
            }
        }
        return res;
    }

    const Entry* getLatestEntry() const
    {
        const Entry* res = nullptr;
        if (entries.getCount())
        {
            res = &entries.getLast();
        }
        return res;
    }

    PragmaWarningSpecifier getLatestSpecifier() const
    {
        PragmaWarningSpecifier res = PragmaWarningSpecifier::Default;
        if (entries.getCount())
        {
            res = entries.getLast().specifier;
        }
        return res;
    }

    void addEntry(
        SourceLoc::RawValue location,
        PragmaWarningSpecifier specifier,
        const Entry* poppingFrom,
        DiagnosticSink* sink,
        int id,
        SourceLoc debugLoc)
    {
        SourceLoc::RawValue maxKnownLocation =
            entries.getCount() ? entries.getLast().location : SourceLoc::RawValue(0);
        // Add on top
        if (location > maxKnownLocation)
        {
            // Add a new entry only if necessary
            if (getLatestSpecifier() != specifier || specifier == PragmaWarningSpecifier::Once)
            {
                Entry e;
                e.specifier = specifier;
                e.location = location;
                if (specifier == PragmaWarningSpecifier::Once)
                {
                    if (poppingFrom)
                    {
                        SLANG_ASSERT(poppingFrom->specifier == PragmaWarningSpecifier::Once);
                        if (poppingFrom->payload >= 0)
                        {
                            e.payload = poppingFrom->payload;
                        }
                        else
                        {
                            e.payload = static_cast<int>(poppingFrom - entries.begin());
                        }
                    }
                    else
                    {
                        e.payload = -1;
                    }
                }
                else
                {
                    e.debugLocation = debugLoc.getRaw();
                }
                entries.add(e);
            }
        }
        else
        {
            if (sink)
            {
                sink->diagnose(Diagnostics::PragmaWarningCannotInsertHere{
                    .id = String(id),
                    .location = debugLoc});
                const Entry* prevEntry = findEntry(location);
                if (prevEntry && prevEntry->specifier == PragmaWarningSpecifier::Suppress)
                {
                    sink->diagnose(Diagnostics::PragmaWarningPointSuppress{
                        .id = String(id),
                        .location = SourceLoc::fromRaw(prevEntry->debugLocation)});
                }
            }
        }
    }

    void addEntryForPragmaPop(
        SourceLoc::RawValue location,
        SourceLoc::RawValue pushedLocation,
        DiagnosticSink* sink,
        int id,
        SourceLoc debugLoc)
    {
        const Entry* poppingFrom = findEntry(pushedLocation);
        addEntry(
            location,
            poppingFrom ? poppingFrom->specifier : PragmaWarningSpecifier::Default,
            poppingFrom,
            sink,
            id,
            debugLoc);
    }
};

struct WarningStateTracker : SourceWarningStateTrackerBase
{
    SourceManager* sourceManager = nullptr;
    Dictionary<int, WarningTimeline> mapDiagnosticIdToTimeline = {};
    List<SourceLoc> stack = {};

    // Running absolute-location counter, persisted across the separate `preprocessSource`
    // passes that share this tracker (each `__include`d file is preprocessed in its own
    // pass with a fresh `Preprocessor`). Persisting it keeps the timeline's absolute-location
    // axis globally monotonic across files, instead of every pass restarting from 0 and
    // colliding in the shared timeline (shader-slang/slang#11473).
    SourceLoc::RawValue persistedAbsoluteSourceLocCounter = 0;

    WarningStateTracker(SourceManager* sourceManager = nullptr)
        : sourceManager(sourceManager)
    {
    }

    SourceLoc::RawValue getAbsoluteLocation(SourceLoc loc) const
    {
        return sourceManager ? sourceManager->getAbsoluteLocation(loc) : loc.getRaw();
    }

    virtual Severity consumeWarningSeverity(SourceLoc location, int id, Severity severity) override
    {
        Severity res = severity;
        WarningTimeline* timeline = mapDiagnosticIdToTimeline.tryGetValue(id);
        if (!timeline)
            return res;
        SourceLoc::RawValue absoluteLoc = getAbsoluteLocation(location);
        PragmaWarningSpecifier spec = timeline->consumeSpecifier(absoluteLoc);
        if (spec == PragmaWarningSpecifier::Disable || spec == PragmaWarningSpecifier::Suppress)
        {
            res = Severity::Disable;
        }
        else if (spec == PragmaWarningSpecifier::Error)
        {
            res = Severity::Error;
        }
        return res;
    }

    void addEntry(
        SourceLoc location,
        SourceLoc nextLineEnd,
        int id,
        PragmaWarningSpecifier specifier,
        DiagnosticSink* sink = nullptr)
    {
        WarningTimeline& timeline = mapDiagnosticIdToTimeline[id];
        auto absLoc = getAbsoluteLocation(location);
        PragmaWarningSpecifier prev = timeline.getLatestSpecifier();
        auto lastEntry = timeline.getLatestEntry();
        timeline.addEntry(absLoc, specifier, nullptr, sink, id, location);
        if (specifier == PragmaWarningSpecifier::Suppress)
        {
            auto nextAbsLoc = getAbsoluteLocation(nextLineEnd);
            timeline.addEntry(nextAbsLoc, prev, lastEntry, sink, id, nextLineEnd);
        }
    }

    void addPragmaPush(SourceLoc location) { stack.add(location); }

    void addPragmaPop(SourceLoc location, DiagnosticSink* sink = nullptr)
    {
        if (stack.getCount())
        {
            const SourceLoc pushed = stack.getLast();
            stack.removeLast();
            if (mapDiagnosticIdToTimeline.getCount())
            {
                const SourceLoc::RawValue absLoc = getAbsoluteLocation(location);
                const SourceLoc::RawValue absPushed = getAbsoluteLocation(pushed);
                for (auto& [id, timeline] : mapDiagnosticIdToTimeline)
                {
                    timeline.addEntryForPragmaPop(absLoc, absPushed, sink, id, location);
                }
            }
        }
        else if (sink)
        {
            sink->diagnose(Diagnostics::PragmaWarningPopEmpty{.location = location});
        }
    }
};

/// State of the preprocessor
struct Preprocessor
{
    /// Diagnostics sink to use when writing messages
    DiagnosticSink* sink = nullptr;

    /// Functionality for looking up files in a `#include` directive
    IncludeSystem* includeSystem = nullptr;

    /// A stack of "active" input files
    InputFile* m_currentInputFile = nullptr;

    // TODO: We could split the macro environment into a `globalEnv`
    // and a `superGlobalEnv` such that built-in macros like `__FILE__`
    // and `__LINE__` are defined in the super-global environment so
    // that they can be shadowed by user-defined macros but will again
    // be available after an `#undef`.

    /// Currently-defined macros
    Environment globalEnv;

    /// A pre-allocated token that can be returned to represent end-of-input situations.
    Token endOfFileToken;

    /// Callback handlers
    PreprocessorHandler* handler = nullptr;

    /// The unique identities of any paths that have issued `#pragma once` directives to
    /// stop them from being included again.
    HashSet<String> pragmaOnceUniqueIdentities;

    /// The unique identities of any paths that have been included already.
    /// This is used to detect cycles in #includes.
    HashSet<String> includedFiles;

    WarningStateTracker* warningStateTracker = nullptr;

    /// Name pool to use when creating `Name`s from strings
    NamePool* namePool = nullptr;

    /// The pool for every token created by this preprocessing operation.
    TokenPool* tokenPool = nullptr;

    /// File system to use when looking up files
    ISlangFileSystemExt* fileSystem = nullptr;

    /// Source manager to use when loading source files
    SourceManager* sourceManager = nullptr;

    /// Stores the initiating macro source location.
    SourceLoc initiatingMacroSourceLoc;

    /// Source language and directive location discovered in the source text.
    SourceLanguageDirective sourceLanguageDirective;

    SlangLanguageVersion languageVersion = SLANG_LANGUAGE_VERSION_UNKNOWN;

    /// Stores macro definition and invocation info for language server.
    PreprocessorContentAssistInfo* contentAssistInfo = nullptr;

    NamePool* getNamePool() { return namePool; }
    TokenPool* getTokenPool() { return tokenPool; }
    SourceManager* getSourceManager() { return sourceManager; }

    SourceLoc::RawValue absoluteSourceLocCounter = 0;

    /// Push a new input file onto the input stack of the preprocessor
    void pushInputFile(InputFile* inputFile, SourceLoc location, String fileIdentity);

    /// Pop the inner-most input file from the stack of input files
    void popInputFile();
};

static void reportMacroDefinitionForContentAssist(Preprocessor* preprocessor, MacroDefinition* def)
{
    if (!preprocessor->contentAssistInfo)
        return;

    MacroDefinitionContentAssistInfo info;
    info.name = def->getName();
    info.loc = def->getLoc();
    info.tokenList = def->tokens.getTokens();
    for (auto param : def->params)
    {
        MacroDefinitionContentAssistInfo::Param p;
        p.isVariadic = param.isVariadic;
        p.name = param.nameLoc.name;
        info.params.add(p);
    }
    preprocessor->contentAssistInfo->macroDefinitions.add(info);
}

static void reportMacroInvocationForContentAssist(
    Preprocessor* preprocessor,
    MacroInvocation* invocation)
{
    if (!preprocessor->contentAssistInfo)
        return;
    if (preprocessor->m_currentInputFile && preprocessor->m_currentInputFile->isIncludedFile())
        return;
    MacroInvocationContentAssistInfo info;
    info.name = invocation->getMacroDefinition()->getName();
    info.loc = invocation->getInvocationLoc();

    preprocessor->contentAssistInfo->macroInvocations.add(info);
}

static void reportIncludeFileForContentAssist(Preprocessor* preprocessor, Token token, String path)
{
    if (!preprocessor->contentAssistInfo)
        return;
    if (preprocessor->m_currentInputFile && preprocessor->m_currentInputFile->isIncludedFile())
        return;
    FileIncludeContentAssistInfo info;
    info.loc = token.getLoc();
    info.length = (int)token.getLogicalSpellingLength();
    info.path = path;
    preprocessor->contentAssistInfo->fileIncludes.add(info);
}

// static Token AdvanceToken(Preprocessor* preprocessor);

// Convenience routine to access the diagnostic sink
static DiagnosticSink* GetSink(Preprocessor* preprocessor)
{
    return preprocessor->sink;
}

DiagnosticSink* InputStream::getSink()
{
    return GetSink(m_preprocessor);
}

TokenPool* InputStream::getTokenPool()
{
    return m_preprocessor->getTokenPool();
}

//
// Basic Input Handling
//

LexerInputStream::LexerInputStream(Preprocessor* preprocessor, SourceView* sourceView)
    : Super(preprocessor)
{
    m_lexer.initialize(
        sourceView,
        GetSink(preprocessor),
        preprocessor->getNamePool(),
        preprocessor->getTokenPool());
}

InputFile::InputFile(Preprocessor* preprocessor, SourceView* sourceView)
{
    m_preprocessor = preprocessor;

    m_lexerStream = new LexerInputStream(preprocessor, sourceView);
    m_expansionStream = new ExpansionInputStream(preprocessor, m_lexerStream);
}

InputFile::~InputFile()
{
    // We start by deleting any remaining conditionals on the conditional stack.
    //
    // Note: This should only come up in the case where a conditional was not
    // terminated before the end of the file.
    //
    Conditional* parentConditional = nullptr;
    for (auto conditional = m_conditional; conditional; conditional = parentConditional)
    {
        parentConditional = conditional->parent;
        delete conditional;
    }

    // Note: We only delete the expansion strema here because the lexer
    // stream is being used as the "base" stream of the expansion stream,
    // and the expansion stream takes responsibility for deleting it.
    //
    delete m_expansionStream;
}

//
// Macros
//


// Find the currently-defined macro of the given name, or return NULL
static MacroDefinition* LookupMacro(Environment* environment, Name* name)
{
    for (Environment* e = environment; e; e = e->parent)
    {
        MacroDefinition* macro = NULL;
        if (e->macros.tryGetValue(name, macro))
            return macro;
    }

    return NULL;
}

bool MacroInvocation::isBusy(MacroDefinition* macro, MacroInvocation* duringMacroInvocation)
{
    for (auto busyMacroInvocation = duringMacroInvocation; busyMacroInvocation;
         busyMacroInvocation = busyMacroInvocation->m_nextBusyMacroInvocation)
    {
        if (busyMacroInvocation->m_macro == macro)
            return true;
    }
    return false;
}

MacroInvocation::MacroInvocation(
    Preprocessor* preprocessor,
    MacroDefinition* macro,
    SourceLoc macroInvocationLoc,
    SourceLoc initiatingMacroInvocationLoc,
    TokenFlags flags)
    : Super(preprocessor)
{
    m_macro = macro;
    m_firstBusyMacroInvocation = this;
    m_macroInvocationLoc = macroInvocationLoc;
    m_initiatingMacroInvocationLoc = initiatingMacroInvocationLoc;
    m_invocationFlags = flags;
}

void MacroInvocation::prime(MacroInvocation* nextBusyMacroInvocation)
{
    m_nextBusyMacroInvocation = nextBusyMacroInvocation;

    _initCurrentOpStream();
    m_lookaheadToken = _readTokenImpl();

    // In `<NAME>`, whitespace in `#define NAME file.h` is outside the replacement.
    // The first surviving result instead inherits the context of this use of `NAME`.
    m_hasTokens = !m_lookaheadToken.is<EndOfFileToken>();
    m_lookaheadToken = withLeadingFlags(m_lookaheadToken, m_invocationFlags);

    reportMacroInvocationForContentAssist(m_preprocessor, this);
}

void ExpansionInputStream::_pushMacroInvocation(MacroInvocation* expansion)
{
    m_inputStreams.push(expansion);
    m_lookaheadToken = m_inputStreams.readToken();
}

/// Parse one macro argument and return it in the form of a macro
///
/// Assumes as a precondition that the caller has already checked
/// for a closing `)` or end-of-input token.
///
/// Does not consume any closing `)` or `,` for the argument.
///
MacroInvocation::Arg ExpansionInputStream::_parseMacroArg(MacroInvocation* macroInvocation)
{
    // Create the argument, represented as a special flavor of macro
    //
    MacroInvocation::Arg arg;
    arg.beginTokenIndex = macroInvocation->m_argTokens.getCount();

    // We will now read the tokens that make up the argument.
    //
    // We need to keep track of the nesting depth of parentheses,
    // because arguments should only break on a `,` that is
    // not properly nested in balanced parentheses.
    //
    int nestingDepth = 0;
    for (;;)
    {
        arg.endTokenIndex = macroInvocation->m_argTokens.getCount();

        m_inputStreams.skipLineDelimiters();
        Token token = m_inputStreams.peekToken();
        macroInvocation->m_argTokens.add(token);

        switch (token.getTypeTag())
        {
        case TokenType::EndOfFile:
            // End of input means end of the argument.
            // It is up to the caller to diagnose the
            // lack of a closing `)`.
            return arg;

        case TokenType::RParent:
            // If we see a right paren when we aren't nested
            // then we are at the end of an argument.
            //
            if (nestingDepth == 0)
            {
                return arg;
            }
            // Otherwise we decrease our nesting depth, add
            // the token, and keep going
            nestingDepth--;
            break;

        case TokenType::Comma:
            // If we see a comma when we aren't nested
            // then we are at the end of an argument
            if (nestingDepth == 0)
            {
                return arg;
            }
            // Otherwise we add it as a normal token
            break;

        case TokenType::LParent:
            // If we see a left paren then we need to
            // increase our tracking of nesting
            nestingDepth++;
            break;

        default:
            break;
        }

        // Add the token and continue parsing.
        m_inputStreams.readToken();
    }
}

/// Parse the arguments to a function-like macro invocation.
///
/// This function assumes the opening `(` has already been parsed,
/// and it leaves the closing `)`, if any, for the caller to consume.
///
void ExpansionInputStream::_parseMacroArgs(MacroDefinition* macro, MacroInvocation* expansion)
{
    // There is a subtle case here, which is when a macro expects
    // exactly one non-variadic parameter, but the argument list is
    // empty. E.g.:
    //
    //      #define M(x) /* whatever */
    //
    //      M()
    //
    // In this case we should parse a single (empty) argument, rather
    // than issue an error because of there apparently being zero
    // arguments.
    //
    // In all other cases (macros that do not have exactly one
    // parameter, plus macros with a single variadic parameter) we
    // should treat an empty argument list as zero
    // arguments for the purposes of error messages (since that is
    // how a programmer is likely to view/understand it).
    //
    Index paramCount = macro->params.getCount();
    if (paramCount != 1 || macro->isVariadic())
    {
        // If there appear to be no arguments because the next
        // token would close the argument list, then we bail
        // out immediately.
        //
        switch (m_inputStreams.peekTokenType())
        {
        case TokenType::RParent:
        case TokenType::EndOfFile:
            // Even a zero-argument invocation needs an endpoint for the empty
            // slice used when its variadic parameter is expanded.
            expansion->m_argTokens.add(m_inputStreams.peekToken());
            return;
        }
    }

    // Otherwise, we have one or more arguments.
    for (;;)
    {
        // Parse an argument.
        MacroInvocation::Arg arg = _parseMacroArg(expansion);
        expansion->m_args.add(arg);

        // After consuming one macro argument, we look at
        // the next token to decide what to do.
        //
        switch (m_inputStreams.peekTokenType())
        {
        case TokenType::RParent:
        case TokenType::EndOfFile:
            // if we see a closing `)` or the end of
            // input, we know we are done with arguments.
            //
            return;

        case TokenType::Comma:
            // We parse arguments directly from `m_inputStreams`, while the
            // expansion stream's cache still contains the macro name. We must
            // consume this comma from the argument stream before reading the
            // next argument; consuming the cached name would leave an empty
            // argument in front of the comma.
            m_inputStreams.readToken();
            break;

        default:
            // Any other token represents a syntax error.
            //
            // TODO: We could try to be clever here in deciding
            // whether to break out of parsing macro arguments,
            // or whether to "recover" and continue to scan
            // ahead for a closing `)`. For now it is simplest
            // to just bail.
            //
            getSink()->diagnose(Diagnostics::ErrorParsingToMacroInvocationArgument{
                .argIndex = int(paramCount),
                .macroName = macro->getName(),
                .location = m_inputStreams.peekLoc()});
            return;
        }
    }
}

// Check whether the current token on the given input stream should be
// treated as a macro invocation, and if so set up state for expanding
// that macro.
void ExpansionInputStream::_maybeBeginMacroInvocation()
{
    // We first obtain an unexpanded token. Its producing streams remain active
    // while we decide whether expanding its name would recursively invoke a macro.
    _ensureLookaheadToken();
    auto preprocessor = m_preprocessor;

    // We iterate because the first token in the expansion of one
    // macro may be another macro invocation.
    for (;;)
    {
        // The "next" token to be read is already in our `m_lookeadToken`
        // member, so we can simply inspect it.
        //
        // We also care about where that token came from (which input stream).
        //
        Token token = m_lookaheadToken;

        // If the token is not an identifier, then it can't possibly name a macro.
        //
        if (token.getTypeTag() != TokenType::Identifier)
        {
            return;
        }

        // We will look for a defined macro matching the name.
        //
        // If there isn't one this couldn't possibly be the start of a macro
        // invocation.
        //
        Name* name = token.getName();
        MacroDefinition* macro = LookupMacro(&preprocessor->globalEnv, name);
        if (!macro)
        {
            return;
        }

        // Now we get to the slightly trickier cases.
        //
        // *If* the identifier names a macro, but we are currently in the
        // process of expanding the same macro (possibly via multiple
        // nested expansions) then we don't want to expand it again.
        //
        // We determine which macros are currently being expanded
        // by looking at the input stream assocaited with that one
        // token of lookahead.
        //
        // Note: it is critical here that `m_inputStreams.getTopStream()`
        // returns the top-most stream that was active when `m_lookaheadToken`
        // was consumed. This means that an `InputStreamStack` cannot
        // "pop" an input stream that it at its end until after something
        // tries to read an additional token.
        //
        auto activeStream = m_inputStreams.getTopStream();

        // Each input stream keeps track of a linked list of the `MacroInvocation`s
        // that are considered "busy" while reading from that stream.
        //
        auto busyMacros = activeStream->getFirstBusyMacroInvocation();

        // If the macro is busy (already being expanded), we don't try to expand
        // it again, becaues that would trigger recursive/infinite expansion.
        //
        if (MacroInvocation::isBusy(macro, busyMacros))
            return;

        // At this point we know that the lookahead token names a macro
        // definition that is not busy. it is *very* likely that we are
        // going to be expanding a macro.
        //
        // If we aren't already expanding a macro (meaning that the
        // current stream tokens are being read from is the "base" stream
        // that expansion is being applied to), then we want to consider
        // the location of this invocation as the "initiating" macro
        // invocation location for things like `__LINE__` uses inside
        // of macro bodies.
        //
        if (!m_isInExpansion && activeStream == m_base)
        {
            m_initiatingMacroInvocationLoc = token.getLoc();
        }

        // The next steps depend on whether or not we are dealing
        // with a funciton-like macro.
        //
        switch (macro->flavor)
        {
        default:
            {
                // Object-like macros (whether builtin or user-defined) are the easy case.
                //
                // We simply create a new macro invocation based on the macro definition,
                // prime its input stream, and then push it onto our stack of active
                // macro invocations.
                //
                // Note: the macros that should be considered "busy" during the invocation
                // are all those that were busy at the time we read the name of the macro
                // to be expanded.
                //
                MacroInvocation* invocation = new MacroInvocation(
                    preprocessor,
                    macro,
                    token.getLoc(),
                    m_initiatingMacroInvocationLoc,
                    token.getFlags());
                invocation->prime(busyMacros);
                _pushMacroInvocation(invocation);
            }
            break;

        case MacroDefinition::Flavor::FunctionLike:
            {
                // The function-like macro case is more complicated, primarily because
                // of the need to handle arguments. The arguments of a function-like
                // macro are expected to be tokens inside of balanced `()` parentheses.
                //
                // One special-case rule of the C/C++ preprocessor is that if the
                // name of a function-like macro is *not* followed by a `(`, then
                // it will not be subject to macro expansion. This design choice is
                // motivated by wanting to be able to create a macro that handles
                // direct calls to some primitive, along with a true function that handles
                // cases where it is used in other ways. E.g.:
                //
                //      extern int coolFunction(int x);
                //
                //      #define coolFunction(x) x^0xABCDEF
                //
                //      int x = coolFunction(3); // uses the macro
                //      int (*functionPtr)(int) f = coolFunction; // uses the function
                //
                // While we don't expect users to make heavy use of this feature in Slang,
                // it is worthwhile to try to stay compatible.
                //
                // Because the macro name is already in `m_lookaheadToken`, we can peak
                // at the underlying input stream to see if the next non-whitespace
                // token after the lookahead is a `(`.
                //
                m_inputStreams.skipLineDelimiters();
                Token maybeLeftParen = m_inputStreams.peekToken();
                if (maybeLeftParen.getTypeTag() != TokenType::LParent)
                {
                    // If we see a token other then `(` then we aren't suppsoed to be
                    // expanding the macro after all. Luckily, there is no state
                    // that we have to rewind at this point, because we never committed
                    // to macro expansion or consumed any (non-whitespace) tokens after
                    // the lookahead.
                    //
                    // We can simply bail out of looking for macro invocations, and the
                    // next read of a token will consume the lookahead token (the macro
                    // name) directly.
                    //
                    return;
                }

                // If we saw an opening `(`, then we know we are starting some kind of
                // macro invocation, although we don't yet know if it is well-formed.
                //
                MacroInvocation* invocation = new MacroInvocation(
                    preprocessor,
                    macro,
                    token.getLoc(),
                    m_initiatingMacroInvocationLoc,
                    token.getFlags());

                // We start by consuming the opening `(` that we checked for above.
                //
                Token leftParen = m_inputStreams.readToken();
                SLANG_ASSERT(leftParen.getTypeTag() == TokenType::LParent);

                // Next we parse any arguments to the macro invocation, which will
                // consist of `()`-balanced sequences of tokens separated by `,`s.
                //
                _parseMacroArgs(macro, invocation);
                Index argCount = invocation->getArgCount();

                // We expect th arguments to be followed by a `)` to match the opening
                // `(`, and if we don't find one we need to diagnose the issue.
                //
                if (m_inputStreams.peekTokenType() == TokenType::RParent)
                {
                    m_inputStreams.readToken();
                }
                else
                {
                    GetSink(preprocessor)
                        ->diagnose(Diagnostics::ExpectedTokenInMacroArguments{
                            .expectedToken = TokenTypeToString(TokenType::RParent),
                            .location = m_inputStreams.peekLoc()});
                }

                // The number of arguments at the macro invocation site might not
                // match the number of arguments declared for the macro. In this
                // case we diagnose an issue *and* skip expansion of this invocation
                // (it effectively expands to zero new tokens).
                //
                const Index paramCount = Index(macro->params.getCount());
                if (!macro->isVariadic())
                {
                    // The non-variadic case is simple enough: either the argument
                    // count exactly matches the required parameter count, or we
                    // diagnose an error.
                    //
                    if (argCount != paramCount)
                    {
                        GetSink(preprocessor)
                            ->diagnose(Diagnostics::WrongNumberOfArgumentsToMacro{
                                .expected = int(paramCount),
                                .got = int(argCount),
                                .location = leftParen.getLoc()});
                        // The invocation was never pushed onto the input stream
                        // stack (which owns and eventually deletes its streams),
                        // so it must be freed here.
                        delete invocation;
                        return;
                    }
                }
                else
                {
                    // In the variadic case, we only require arguments for the
                    // non-variadic parameters (all but the last one). In addition,
                    // we do not consider it an error to have more than the required
                    // number of arguments.
                    //
                    Index requiredArgCount = paramCount - 1;
                    if (argCount < requiredArgCount)
                    {
                        GetSink(preprocessor)
                            ->diagnose(Diagnostics::WrongNumberOfArgumentsToMacro{
                                .expected = int(requiredArgCount),
                                .got = int(argCount),
                                .location = leftParen.getLoc()});
                        // See the non-variadic mismatch above: not pushed, so
                        // freed here.
                        delete invocation;
                        return;
                    }
                }

                // Now that the arguments have been parsed and validated,
                // we are ready to proceed with expansion of the macro invocation.
                //
                // The main subtle thing we have to figure out is which macros should be considered
                // "busy" during the expansion of this function-like macro invocation.
                //
                // In the case of an object-like macro invocation:
                //
                //      1 + M + 2
                //            ^
                //
                // Input will have just read in the `M` token that names the macro
                // so we needed to consider whatever macro invocations had been in
                // flight (even if they were at their end) when checking if `M`
                // was busy.
                //
                // In the case of a function-like macro invocation:
                //
                //      1 + F ( A, B, C ) + 2
                //                        ^
                //
                // we take the busy list of the stream that the closing `)` was read
                // from, which is the top stream once argument parsing is done. That
                // may differ from the stream the macro name came from. Consider:
                //
                //      #define M F
                //      #define F(x) M
                //      M(1)
                //
                // `F` is read from the expansion of `M`, but reading `(` runs past
                // the end of that stream and pops it. The `busyMacros` computed
                // from the name token's stream may therefore be dangling, so we
                // need to fetch a new copy.
                //
                // We use the stream the `)` came from, not the stream the *next*
                // token will come from, because the `)` may be the last token of
                // an enclosing macro's body. Consider:
                //
                //      #define A() B()
                //      #define B() A()
                //      A()
                //
                // Reading the `)` of the `B()` in `A`'s body leaves `A`'s stream
                // exhausted but still on the stack. That stream correctly lists `A`
                // as busy. The next token comes from the file, whose list does not
                // include `A`, so `B` would expand without `A` being busy, and we
                // would get stuck in a cycle.
                //
                auto closeStream = m_inputStreams.getTopStream();
                auto busyMacrosForFunctionLikeInvocation =
                    closeStream->getFirstBusyMacroInvocation();

                invocation->prime(busyMacrosForFunctionLikeInvocation);
                _pushMacroInvocation(invocation);
            }
            break;
        }
    }
}

Token MacroInvocation::_readTokenImpl()
{
    // The `MacroInvocation` type maintains an invariant that after each
    // call to `_readTokenImpl`:
    //
    // * The `m_currentOpStreams` stack will be non-empty
    //
    // * The input state in `m_currentOpStreams` will correspond to the
    //   macro definition op at index `m_macroOpIndex`
    //
    // * The next token read from `m_currentOpStreams` will not be an EOF
    //   *unless* the expansion has reached the end of the macro invocaiton
    //
    // The first time `_readTokenImpl()` is called, it will only be able
    // to rely on the weaker invariant guaranteed by `_initCurrentOpStream()`:
    //
    // * The `m_currentOpStreams` stack will be non-empty
    //
    // * The input state in `m_currentOpStreams` will correspond to the
    //   macro definition op at index `m_macroOpIndex`
    //
    // * The next token read from `m_currentOpStreams` may be an EOF if
    //   the current op has an empty expansion.
    //
    // In either of those cases, we can start by reading the next token
    // from the expansion of the current op.
    //
    Token token = _readCurrentOpToken();
    Index tokenOpIndex = m_macroOpIndex;

    // Once we've read that `token`, we need to work to establish or
    // re-establish our invariant, which we do by looping until we are
    // in a valid state.
    //
    for (;;)
    {
        // At the start of the loop, we already have the weaker invariant
        // guaranteed by `_initCurrentOpStream()`: the current op stream
        // is in a consistent state, but it *might* be at its end.
        //
        // If the current stream is *not* at its end, then we seem to
        // have the stronger invariant as well, and we can return.
        //
        if (m_currentOpStreams.peekTokenType() != TokenType::EndOfFile)
        {
            // We know that we have tokens remaining to read from
            // `m_currentOpStreams`, and we thus expect that the
            // `token` we just read must also be a non-EOF token.
            //
            // Note: This case is subtle, because this might be the first invocation
            // of `_readTokenImpl()` after the `_initCurrentOpStream()` call
            // as part of `prime()`. It seems that if the first macro op had
            // an empty expansion, then `token` might be the EOF for that op.
            //
            // That detail is handled below in the logic for switching to a new
            // macro op.
            //
            SLANG_ASSERT(token.getTypeTag() != TokenType::EndOfFile);

            // We can safely return with our invaraints intact, because
            // the next attempt to read a token will read a non-EOF.
            //
            return token;
        }

        // Otherwise, we have reached the end of the tokens coresponding
        // to the current op, and we want to try to advance to the next op
        // in the macro definition.
        //
        Index currentOpIndex = m_macroOpIndex;
        Index nextOpIndex = currentOpIndex + 1;

        // However, if we are already working on the last op in the macro
        // definition, then the next op index is out of range and we don't
        // want to advance. Instead we will keep the state of the macro
        // invocation where it is: at the end of the last op, returning
        // EOF tokens forever.
        //
        // Note that in this case we do not care whether `token` is an EOF
        // or not, because we expect the last op to yield an EOF at the
        // end of the macro expansion.
        //
        if (nextOpIndex == m_macro->ops.getCount())
        {
            return token;
        }

        // Because `m_currentOpStreams` is at its end, we can pop all of
        // those streams to reclaim their memory before we push any new
        // ones.
        //
        // A later empty operation may precede a token we have not read yet.
        // We save that gap for the next read, without changing the held `token`.
        TokenFlags trailingFlags = m_currentOpStreams.getTrailingFlags();
        m_pendingFlags |= trailingFlags;
        m_currentOpStreams.popAll();

        // Now we've commited to moving to the next op in the macro
        // definition, and we want to push appropriate streams onto
        // the stack of input streams to represent that op.
        //
        m_macroOpIndex = nextOpIndex;
        auto const& nextOp = m_macro->ops[nextOpIndex];

        // What we do depends on what the next op's opcode is.
        //
        switch (nextOp.opcode)
        {
        default:
            {
                // All of the easy cases are handled by `_initCurrentOpStream()`
                // which also gets invoked in the logic of `MacroInvocation::prime()`
                // to handle the first op in the definition.
                //
                // This operation will set up `m_currentOpStreams` so that it
                // accurately reflects the expansion of the op at index `m_macroOpIndex`.
                //
                // What it will *not* do is guarantee that the expansion for that
                // op is non-empty. We will thus continue the outer `for` loop which
                // checks whether the current op (which we just initialized here) is
                // already at its end.
                //
                _initCurrentOpStream();

                // Before we go back to the top of the loop, we need to deal with the
                // important corner case where `token` might have been an EOF because
                // the very first op in a macro body had an empty expansion, e.g.:
                //
                //      #define TWELVE(X) X 12 X
                //      TWELVE()
                //
                // In this case, the first `X` in the body of the macro will expand
                // to nothing, so once that op is set up by `_initCurrentOpStrem()`
                // the `token` we read here will be an EOF.
                //
                // The solution is to detect when all preceding ops considered by
                // this loop have been EOFs, and setting the value to the first
                // non-EOF token read.
                //
                if (token.getTypeTag() == TokenType::EndOfFile)
                {
                    token = _readCurrentOpToken();
                    tokenOpIndex = m_macroOpIndex;
                }
            }
            break;

        case MacroDefinition::Opcode::TokenPaste:
            {
                // The more complicated case is a token paste (`##`).
                //
                Index tokenPasteTokenIndex = nextOp.index0;
                SourceLoc tokenPasteLoc =
                    m_macro->tokens.getTokens()[tokenPasteTokenIndex].getLoc();

                // A `##` must always appear between two macro ops (whether literal tokens
                // or macro parameters) and it is supposed to paste together the last
                // token from the left op with the first token from the right op.
                //
                // We will accumulate the pasted token as a string and then re-lex it.
                //
                StringBuilder pastedContent;

                // Pasting replaces the left operand's position, even if that operand
                // is empty. Whitespace around `##` is not part of the pasted result.
                TokenFlags pasteFlags = trailingFlags;
                if (tokenOpIndex == nextOpIndex - 1)
                {
                    if (!token.is<EndOfFileToken>())
                        pasteFlags = token.getFlags();
                }
                pasteFlags |= m_pendingFlags;

                // Note that this is *not* the same as saying that we paste together the
                // last token the preceded the `##` with the first token that follows it.
                // In particular, if you have `L ## R` and either `L` or `R` has an empty
                // expansion, then the `##` should treat that operand as empty.
                //
                // As such, there's a few cases to consider here.

                // TODO: An extremely special case is the gcc-specific extension that allows
                // the use of `##` for eliding a comma when there are no arguments for a
                // variadic paameter, e.g.:
                //
                //      #define DEBUG(VALS...) debugImpl(__FILE__, __LINE__, ## VALS)
                //
                // Without the `##`, that case would risk producing an expression with a trailing
                // comma when invoked with no arguments (e.g., `DEBUG()`). The gcc-specific
                // behavior for `##` in this case discards the comma instead if the `VALS`
                // parameter had no arguments (which is *not* the same as having a single empty
                // argument).
                //
                // We could implement matching behavior in Slang with special-case logic here, but
                // doing so adds extra complexity so we may be better off avoiding it.
                //
                // The Microsoft C++ compiler automatically discards commas in a case like this
                // whether or not `##` has been used, except when certain flags to enable strict
                // compliance to standards are used. Emulating this behavior would be another
                // option.
                //
                // Later version of the C++ standard add `__VA_OPT__(...)` which can be used to
                // include/exclude tokens in an expansion based on whether or not any arguments
                // were provided for a variadic parameter. This is a relatively complicated feature
                // to try and replicate
                //
                // For Slang it may be simplest to solve this problem at the parser level, by
                // allowing trailing commas in argument lists without error/warning. However, if we
                // *do* decide to implement the gcc extension for `##` it would be logical to try to
                // detect and intercept that special case here.

                // If the `tokenOpIndex` that `token` was read from is the op right
                // before the `##`, then we know it is the last token produced by
                // the preceding op (or possibly an EOF if that op's expansion was empty).
                //
                if (tokenOpIndex == nextOpIndex - 1)
                {
                    if (token.getTypeTag() != TokenType::EndOfFile)
                    {
                        pastedContent << token.getLogicalSpelling();
                    }
                }
                else
                {
                    // Otherwise, the op that preceded the `##` was *not* the same op
                    // that produced `token`, which could only happen if that preceding
                    // op was one that was initialized by this loop and then found to
                    // have an empty expansion. As such, we don't need to add anything
                    // onto `pastedContent` in this case.
                }

                // Once we've dealt with the token to the left of the `##` (if any)
                // we can turn our attention to the token to the right.
                //
                // This token will be the first token (if any) to be produced by whatever
                // op follows the `##`. We will thus start by initialiing the `m_currentOpStrems`
                // for reading from that op.
                //
                m_macroOpIndex++;
                _initCurrentOpStream();

                // If the right operand yields at least one non-EOF token, we append
                // that token's logical spelling to our paste result.
                //
                Token rightToken = _readCurrentOpToken();
                if (rightToken.getTypeTag() != TokenType::EndOfFile)
                    pastedContent << rightToken.getLogicalSpelling();
                else
                    m_currentOpStreams.popAll(); // The empty right operand leaves no separator.

                // Now we need to re-lex the token(s) that resulted from pasting, which requires
                // us to create a fresh source file to represent the paste result.
                //
                PathInfo pathInfo = PathInfo::makeTokenPaste();
                SourceManager* sourceManager = m_preprocessor->getSourceManager();
                SourceFile* sourceFile = sourceManager->createSourceFileWithString(
                    pathInfo,
                    pastedContent.produceString());
                SourceView* sourceView =
                    sourceManager->createSourceView(sourceFile, nullptr, tokenPasteLoc);

                Lexer lexer;
                lexer.initialize(
                    sourceView,
                    GetSink(m_preprocessor),
                    m_preprocessor->getNamePool(),
                    getTokenPool());
                auto lexedTokens = lexer.readAllTokens();

                // The `lexedTokens` will always contain at least one token, representing an EOF for
                // the end of the lexed token squence.
                //
                // Because we have concatenated together the content of zero, one, or two different
                // tokens, there are many cases for what the result could be:
                //
                // * The content could lex as zero tokens, followed by an EOF. This would happen if
                //   both the left and right operands to `##` were empty.
                //
                // * The content could lex to one token, followed by an EOF. This could happen if
                //   one operand was empty but not the other, or if the left and right tokens
                //   concatenated to form a single valid token.
                //
                // * The content could lex to more than one token, for cases like `+` pasted with
                // `-`,
                //   where the result is not a valid single token.
                //
                // The first two cases are both considered valid token pastes, while the latter
                // should be diagnosed as a warning, even if it is clear how we can handle it.
                //
                if (lexedTokens.getTokens().getCount() > 2)
                {
                    getSink()->diagnose(Diagnostics::InvalidTokenPasteResult{
                        .token = pastedContent,
                        .location = tokenPasteLoc});
                }

                // No matter what sequence of tokens we got, we can create an input stream to
                // represent them and push it as the representation of the `##` macro definition op.
                //
                // Note: the stream(s) created for the right operand will be on the stack under the
                // new one we push for the pasted tokens, and as such the input state is capable of
                // reading from both the input stream for the `##` through to the input for the
                // right-hand-side op, which is consistent with `m_macroOpIndex`.
                //
                SingleUseInputStream* inputStream =
                    new SingleUseInputStream(m_preprocessor, lexedTokens);
                inputStream->setSubstitutionFlags(pasteFlags);
                m_currentOpStreams.push(inputStream);

                // There's one final detail to cover before we move on. *If* we used `token` as part
                // of the content of the token paste, *or* if `token` is an EOF, then we need to
                // replace it with the first token read from the expansion.
                //
                // (Otherwise, the `##` is being initialized as part of advancing through ops with
                // empty expansion to the right of the op for a non-EOF `token`)
                //
                if ((tokenOpIndex == nextOpIndex - 1) || token.getTypeTag() == TokenType::EndOfFile)
                {
                    // Note that `tokenOpIndex` is being set here to the op index for the
                    // right-hand operand to the `##`. This is appropriate for cases where
                    // you might have chained `##` ops:
                    //
                    //      #define F(X,Y,Z) X ## Y ## Z
                    //
                    // If `Y` expands to a single token, then `X ## Y` should be treated
                    // as the left operand to the `Y ## Z` paste.
                    //
                    token = _readCurrentOpToken();
                    tokenOpIndex = m_macroOpIndex;
                }

                // At this point we are ready to head back to the top of the loop and see
                // if our invariants have been re-established.
            }
            break;
        }
    }
}

void MacroInvocation::_pushSingleTokenStream(
    TokenType tokenType,
    SourceLoc tokenLoc,
    UnownedStringSlice const& content,
    TokenFlags flags)
{
    // We create generated spelling in the pool selected for this preprocessing operation.
    // The pool owns the characters and shares identical generated tokens without
    // attaching trivia from the macro definition or invocation.
    auto pool = getTokenPool();
    Token token = pool->createToken(tokenType, content, tokenLoc, flags);

    TokenList lexedTokens(pool);
    lexedTokens.add(token);

    // Every token list needs to be terminated with an EOF,
    // so we will construct one that matches the location
    // for the `token`.
    //
    Token eofToken = pool->createEndOfFile(
        token.getLoc(),
        TokenFlag::AfterWhitespace | TokenFlag::AtStartOfLine);
    lexedTokens.add(eofToken);

    SingleUseInputStream* inputStream = new SingleUseInputStream(m_preprocessor, lexedTokens);
    m_currentOpStreams.push(inputStream);
}

template<typename F>
void MacroInvocation::_pushStreamForSourceLocBuiltin(TokenType tokenType, F const& valueBuilder)
{
    // The `__LINE__` and `__FILE__` macros will always expand based on
    // the "initiating" source location, which should come from the
    // top-level file instead of any nested macros being expanded.
    //
    const SourceLoc initiatingLoc = m_initiatingMacroInvocationLoc;
    if (!initiatingLoc.isValid())
    {
        // If we cannot find a valid source location for the initiating
        // location, then we will not expand the macro.
        //
        // TODO: Maybe we should issue a diagnostic here?
        //
        return;
    }

    SourceManager* sourceManager = m_preprocessor->getSourceManager();
    HumaneSourceLoc humaneInitiatingLoc = sourceManager->getHumaneLoc(initiatingLoc);

    // The `valueBuilder` provided by the caller will determine what the content
    // of the token will be based on the source location (either to generate the
    // `__LINE__` or the `__FILE__` value).
    //
    StringBuilder content;
    valueBuilder(content, humaneInitiatingLoc);

    // Next we constuct and push an input stream with exactly the token type and content we want.
    //
    _pushSingleTokenStream(tokenType, m_macroInvocationLoc, content.getUnownedSlice());
}

TokenReader MacroInvocation::_getArgTokenRange(Index beginIndex, Index endIndex)
{
    // Argument storage includes separating commas and a closing `)` or EOF.
    // A parameter expansion reads only its selected slice. We supply a distinct
    // zero-width EOF at the stored endpoint so the reader never consumes the delimiter.
    SLANG_RELEASE_ASSERT(beginIndex >= 0);
    SLANG_RELEASE_ASSERT(beginIndex <= endIndex);
    SLANG_RELEASE_ASSERT(endIndex < m_argTokens.getCount());
    auto buffer = m_argTokens.getBuffer();
    auto begin = buffer + beginIndex;
    auto end = buffer + endIndex;
    auto endLoc = buffer[endIndex].getLoc();
    auto endOfFile = getTokenPool()->createEndOfFile(endLoc);
    return TokenReader(begin, end, endOfFile.as<EndOfFileToken>());
}

TokenReader MacroInvocation::_getArgTokens(Index paramIndex)
{
    SLANG_ASSERT(paramIndex >= 0);
    SLANG_ASSERT(paramIndex < m_macro->params.getCount());

    // How we determine the range of argument tokens for a parameter
    // depends on whether or not it is a variadic parameter.
    //
    auto& param = m_macro->params[paramIndex];
    if (!param.isVariadic)
    {
        // The non-variadic case is, as expected, the simpler one.
        //
        // We expect that there must be an argument at the index corresponding
        // to the parameter, and we construct a `TokenReader` that will play
        // back the tokens of that argument.
        //
        // Special case: If we have no arguments but the macro expects one parameter,
        // return an empty token range
        if (m_args.getCount() == 0 && m_macro->params.getCount() == 1)
        {
            return _getArgTokenRange(0, 0);
        }

        SLANG_ASSERT(paramIndex < m_args.getCount());
        auto arg = m_args[paramIndex];
        return _getArgTokenRange(arg.beginTokenIndex, arg.endTokenIndex);
    }
    else
    {
        // In the variadic case, it is possible that we have zero or more
        // arguments that will all need to be played back in any place where
        // the variadic parameter is referenced.
        //
        // The first relevant argument is the one at the index coresponding
        // to the variadic parameter, if any. The last relevant argument is
        // the last argument to the invocation, *if* there was a first
        // relevant argument.
        //
        Index firstArgIndex = paramIndex;
        Index lastArgIndex = m_args.getCount() - 1;

        // One special case is when there are *no* arguments coresponding
        // to the variadic parameter.
        //
        if (firstArgIndex > lastArgIndex)
        {
            // When there are no arguments for the varaidic parameter we will
            // construct an empty token range that comes after the other arguments.
            //
            if (lastArgIndex >= 0)
            {
                auto arg = m_args[lastArgIndex];
                return _getArgTokenRange(arg.endTokenIndex, arg.endTokenIndex);
            }
            else
            {
                return _getArgTokenRange(0, 0);
            }
        }

        // Because the `m_argTokens` array includes the commas between arguments,
        // we can get the token sequence we want simply by making a reader that spans
        // all the tokens between the first and last argument (inclusive) that correspond
        // to the variadic parameter.
        //
        auto firstArg = m_args[firstArgIndex];
        auto lastArg = m_args[lastArgIndex];
        return _getArgTokenRange(firstArg.beginTokenIndex, lastArg.endTokenIndex);
    }
}

void MacroInvocation::_initCurrentOpStream()
{
    // The job of this function is to make sure that `m_currentOpStreams` is set up
    // to refelct the state of the op at `m_macroOpIndex`.
    //
    Index opIndex = m_macroOpIndex;
    auto& op = m_macro->ops[opIndex];

    // As one might expect, the setup logic to apply depends on the opcode for the op.
    //
    switch (op.opcode)
    {
    default:
        SLANG_UNEXPECTED("unhandled macro opcode case");
        break;

    case MacroDefinition::Opcode::RawSpan:
        {
            // A raw span of tokens (no use of macro parameters, etc.) is easy enough
            // to handle. The operands of the op give us the begin/end index of the
            // tokens in the macro definition that we'd like to use.
            //
            Index beginTokenIndex = op.index0;
            Index endTokenIndex = op.index1;

            // Because the macro definition stores its definition tokens directly, we
            // can simply construct a token reader for reading from the tokens in
            // the chosen range, and push a matching input stream.
            //
            auto tokenBuffer = m_macro->tokens.begin();
            auto tokenReader = TokenReader(
                tokenBuffer + beginTokenIndex,
                tokenBuffer + endTokenIndex,
                m_macro->tokens.end()->as<EndOfFileToken>());
            PretokenizedInputStream* stream =
                new PretokenizedInputStream(m_preprocessor, tokenReader);
            m_currentOpStreams.push(stream);
        }
        break;

    case MacroDefinition::Opcode::UnexpandedParam:
        {
            // When a macro parameter is referenced as an operand of a token paste (`##`)
            // it is not subjected to macro expansion.
            //
            // In this case, the zero-based index of the macro parameter was stored in
            // the `index1` operand to the macro op.
            //
            Index paramIndex = op.index1;

            // We can look up the corresponding argument to the macro invocation,
            // which stores a begin/end pair of indices into the raw token stream
            // that makes up the macro arguments.
            //
            auto tokenReader = _getArgTokens(paramIndex);

            // The spellings remain unexpanded, but the first occurrence replaces the
            // parameter's position. Argument-list whitespace is outside that position.
            PretokenizedInputStream* stream =
                new PretokenizedInputStream(m_preprocessor, tokenReader);
            stream->setSubstitutionFlags(m_macro->tokens.getTokens()[op.index0].getFlags());
            m_currentOpStreams.push(stream);
        }
        break;

    case MacroDefinition::Opcode::ExpandedParam:
        {
            // Most uses of a macro parameter will be subject to macro expansion.
            //
            // The initial logic here is similar to the unexpanded case above.
            //
            Index paramIndex = op.index1;
            auto tokenReader = _getArgTokens(paramIndex);
            PretokenizedInputStream* stream =
                new PretokenizedInputStream(m_preprocessor, tokenReader);

            // The only interesting addition to the unexpanded case is that we wrap
            // the stream that "plays back" the argument tokens with a stream that
            // applies macro expansion to them.
            //
            ExpansionInputStream* expansion = new ExpansionInputStream(m_preprocessor, stream);
            expansion->setInitiatingMacroSourceLoc(m_initiatingMacroInvocationLoc);
            // The parameter's position supplies context after prescan removes leading
            // empty macros; neither end of the argument contributes a separator.
            expansion->setSubstitutionFlags(m_macro->tokens.getTokens()[op.index0].getFlags());
            m_currentOpStreams.push(expansion);
        }
        break;

    case MacroDefinition::Opcode::StringizedParam:
        {
            // A macro parameter can also be "stringized" in which case the (unexpanded)
            // argument tokens will be concatenated and escaped to form the content of
            // a string literal.
            //
            // Much of the initial logic is shared with the other parameter cases above.
            //
            Index tokenIndex = op.index0;
            auto loc = m_macro->tokens.getTokens()[tokenIndex].getLoc();

            Index paramIndex = op.index1;
            auto tokenReader = _getArgTokens(paramIndex);

            // A stringized parameter is always a `"`-enclosed string literal
            // (there is no way to stringize things to form a character literal).
            //
            StringBuilder builder;
            builder.appendChar('"');
            for (bool first = true; !tokenReader.isAtEnd(); first = false)
            {
                auto token = tokenReader.readToken();

                // Any whitespace between the tokens of argument must be collapsed into
                // a single space character. Fortunately for us, the lexer has tracked
                // for each token whether it was immediately preceded by whitespace,
                // so we can check for whitespace that precedes any token except the first.
                //
                if (!first && (token.getFlags() & TokenFlag::AfterWhitespace))
                {
                    builder.appendChar(' ');
                }

                // We need to rememember to apply escaping to the content of any tokens
                // being pulled into the string. E.g., this would come up if we end up
                // trying to stringize a literal like `"this"` because we need the resulting
                // token to be `"\"this\""` which includes the quote characters in the string
                // literal value.
                //
                auto handler = StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp);
                handler->appendEscaped(token.getLogicalSpelling(), builder);
            }
            builder.appendChar('"');

            // Once we've constructed the content of the stringized result, we need to push
            // a new single-token stream that represents that content.
            //
            _pushSingleTokenStream(
                TokenType::StringLiteral,
                loc,
                builder.getUnownedSlice(),
                m_macro->tokens.getTokens()[tokenIndex].getFlags());
        }
        break;

    case MacroDefinition::Opcode::BuiltinLine:
        {
            // This is a special opcode used only in the definition of the built-in `__LINE__` macro
            // (note that *uses* of `__LINE__` do not map to this opcode; only the definition of
            // `__LINE__` itself directly uses it).
            //
            // Most of the logic for generating a token from the current source location is wrapped
            // up in a helper routine so that we don't need to duplicate it between this and the
            // `__FILE__` case below.
            //
            // The only key details here are that we specify the type of the token
            // (`IntegerLiteral`) and its content (the value of `loc.line`).
            //
            _pushStreamForSourceLocBuiltin(
                TokenType::IntegerLiteral,
                [=](StringBuilder& builder, HumaneSourceLoc const& loc) { builder << loc.line; });
        }
        break;

    case MacroDefinition::Opcode::BuiltinFile:
        {
            // The `__FILE__` case is quite similar to `__LINE__`, except for the type of token it
            // yields, and the way it computes the desired token content.
            //
            _pushStreamForSourceLocBuiltin(
                TokenType::StringLiteral,
                [=](StringBuilder& builder, HumaneSourceLoc const& loc)
                {
                    auto escapeHandler = StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp);
                    StringEscapeUtil::appendQuoted(
                        escapeHandler,
                        loc.pathInfo.foundPath.getUnownedSlice(),
                        builder);
                });
        }
        break;

    case MacroDefinition::Opcode::TokenPaste:
        // Note: If we ever end up in this case for `Opcode::TokenPaste`, then it implies
        // something went very wrong.
        //
        // A `##` op should not be allowed to appear as the first (or last) token in
        // a macro body, and consecutive `##`s should be treated as a single `##`.
        //
        // When `_initCurrentOpStream()` gets called it is either:
        //
        // * called on the first op in the body of a macro (can't be a token paste)
        //
        // * called on the first op *after* a `##` (can't be another `##`)
        //
        // * explicitly tests for an handles token pastes spearately
        //
        // If we end up hitting the error here, then `_initCurrentOpStream()` is getting
        // called in an inappropriate case.
        //
        SLANG_UNEXPECTED("token paste op in macro expansion");
        break;
    }
}

//
// Preprocessor Directives
//

// When reading a preprocessor directive, we use a context
// to wrap the direct preprocessor routines defines so far.
//
// One of the most important things the directive context
// does is give us a convenient way to read tokens with
// a guarantee that we won't read past the end of a line.
struct PreprocessorDirectiveContext
{
    // The preprocessor that is parsing the directive.
    Preprocessor* m_preprocessor;

    // The directive token (e.g., the `if` in `#if`).
    // Useful for reference in diagnostic messages.
    Token m_directiveToken;

    // Has any kind of parse error been encountered in
    // the directive so far?
    bool m_parseError;

    // Have we done the necessary checks at the end
    // of the directive already?
    bool m_haveDoneEndOfDirectiveChecks;

    /// The input file that the directive appeared in
    ///
    InputFile* m_inputFile;
};

// Get the token for  the preprocessor directive being parsed.
inline Token const& GetDirective(PreprocessorDirectiveContext* context)
{
    return context->m_directiveToken;
}

// Get the name of the directive being parsed.
inline UnownedStringSlice GetDirectiveName(PreprocessorDirectiveContext* context)
{
    return context->m_directiveToken.getLogicalSpelling();
}

// Get the location of the directive being parsed.
inline SourceLoc GetDirectiveLoc(PreprocessorDirectiveContext* context)
{
    return context->m_directiveToken.getLoc();
}

// Wrapper to get the diagnostic sink in the context of a directive.
static inline DiagnosticSink* GetSink(PreprocessorDirectiveContext* context)
{
    return GetSink(context->m_preprocessor);
}

static InputFile* getInputFile(PreprocessorDirectiveContext* context)
{
    return context->m_inputFile;
}

static ExpansionInputStream* getInputStream(PreprocessorDirectiveContext* context)
{
    return context->m_inputFile->getExpansionStream();
}

// Wrapper to get a "current" location when parsing a directive
static SourceLoc PeekLoc(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->peekLoc();
}

// Wrapper to look up a macro in the context of a directive.
static MacroDefinition* LookupMacro(PreprocessorDirectiveContext* context, Name* name)
{
    auto preprocessor = context->m_preprocessor;
    return LookupMacro(&preprocessor->globalEnv, name);
}

// Determine if we have read everything on the directive's line.
static bool IsEndOfLine(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    switch (inputStream->peekRawTokenType())
    {
    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        return true;

    default:
        return false;
    }
}


// Peek one raw token in a directive, without going past the end of the line.
static Token PeekRawToken(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->peekRawToken();
}

// Read one raw token in a directive, without going past the end of the line.
static Token AdvanceRawToken(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->readRawToken();
}

// Peek next raw token type, without going past the end of the line.
static TokenType PeekRawTokenType(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->peekRawTokenType();
}

// Read one token, with macro-expansion, without going past the end of the line.
static Token AdvanceToken(PreprocessorDirectiveContext* context)
{
    if (IsEndOfLine(context))
        return PeekRawToken(context);
    return getInputStream(context)->readToken();
}

// Peek one token, with macro-expansion, without going past the end of the line.
static Token PeekToken(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->peekToken();
}

// Peek next token type, with macro-expansion, without going past the end of the line.
static TokenType PeekTokenType(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputStream(context);
    return inputStream->peekTokenType();
}

// Skip to the end of the line (useful for recovering from errors in a directive)
static void SkipToEndOfLine(PreprocessorDirectiveContext* context)
{
    while (!IsEndOfLine(context))
    {
        AdvanceRawToken(context);
    }
}

static SourceLoc FindNextEndOfLine(
    PreprocessorDirectiveContext* context,
    SourceLoc from,
    UInt lineCount = 1)
{
    auto inputStream = getInputStream(context);
    return inputStream->findNextLineEnd(from, lineCount);
}


// Enum for preprocessor expect diagnostics (used with rich diagnostic system)
enum class PreprocessorExpectDiag
{
    TokenInDirective,   // expectedTokenInPreprocessorDirective - uses directive name
    TokenInExpression,  // expectedTokenInPreprocessorExpression - with opening token note
    TokenInDefinedExpr, // expectedTokenInDefinedExpression - with opening token note
    TokenInMacroParams, // expectedTokenInMacroParameters
};

// ExpectRaw using rich diagnostics
// For TokenInExpression and TokenInDefinedExpr, pass openingToken to include the note
static bool ExpectRaw(
    PreprocessorDirectiveContext* context,
    TokenType tokenType,
    PreprocessorExpectDiag diagKind,
    Token* outToken = nullptr,
    const Token* openingToken = nullptr)
{
    if (PeekRawTokenType(context) != tokenType)
    {
        if (!context->m_parseError)
        {
            auto sink = GetSink(context);
            auto loc = PeekLoc(context);
            auto tokenStr = TokenTypeToString(tokenType);

            switch (diagKind)
            {
            case PreprocessorExpectDiag::TokenInDirective:
                sink->diagnose(Diagnostics::ExpectedTokenInPreprocessorDirective{
                    .expectedToken = tokenStr,
                    .directive = GetDirectiveName(context),
                    .location = loc});
                break;
            case PreprocessorExpectDiag::TokenInExpression:
                sink->diagnose(Diagnostics::ExpectedTokenInPreprocessorExpression{
                    .expectedToken = tokenStr,
                    .openingToken =
                        openingToken ? openingToken->getLogicalSpelling() : UnownedStringSlice(),
                    .location = loc,
                    .openingLoc = openingToken ? openingToken->getLoc() : SourceLoc()});
                break;
            case PreprocessorExpectDiag::TokenInDefinedExpr:
                sink->diagnose(Diagnostics::ExpectedTokenInDefinedExpression{
                    .expectedToken = tokenStr,
                    .openingToken =
                        openingToken ? openingToken->getLogicalSpelling() : UnownedStringSlice(),
                    .location = loc,
                    .openingLoc = openingToken ? openingToken->getLoc() : SourceLoc()});
                break;
            case PreprocessorExpectDiag::TokenInMacroParams:
                sink->diagnose(Diagnostics::ExpectedTokenInMacroParameters{
                    .expectedToken = tokenStr,
                    .location = loc});
                break;
            }
        }
        context->m_parseError = true;
        return false;
    }
    Token const& token = AdvanceRawToken(context);
    if (outToken)
        *outToken = token;
    return true;
}

// Expect using rich diagnostics (with macro expansion)
static bool Expect(
    PreprocessorDirectiveContext* context,
    TokenType tokenType,
    PreprocessorExpectDiag diagKind,
    Token* outToken = nullptr,
    const Token* openingToken = nullptr)
{
    if (PeekTokenType(context) != tokenType)
    {
        if (!context->m_parseError)
        {
            auto sink = GetSink(context);
            auto loc = PeekLoc(context);
            auto tokenStr = TokenTypeToString(tokenType);

            switch (diagKind)
            {
            case PreprocessorExpectDiag::TokenInDirective:
                sink->diagnose(Diagnostics::ExpectedTokenInPreprocessorDirective{
                    .expectedToken = tokenStr,
                    .directive = GetDirectiveName(context),
                    .location = loc});
                break;
            case PreprocessorExpectDiag::TokenInExpression:
                sink->diagnose(Diagnostics::ExpectedTokenInPreprocessorExpression{
                    .expectedToken = tokenStr,
                    .openingToken =
                        openingToken ? openingToken->getLogicalSpelling() : UnownedStringSlice(),
                    .location = loc,
                    .openingLoc = openingToken ? openingToken->getLoc() : SourceLoc()});
                break;
            case PreprocessorExpectDiag::TokenInDefinedExpr:
                sink->diagnose(Diagnostics::ExpectedTokenInDefinedExpression{
                    .expectedToken = tokenStr,
                    .openingToken =
                        openingToken ? openingToken->getLogicalSpelling() : UnownedStringSlice(),
                    .location = loc,
                    .openingLoc = openingToken ? openingToken->getLoc() : SourceLoc()});
                break;
            case PreprocessorExpectDiag::TokenInMacroParams:
                sink->diagnose(Diagnostics::ExpectedTokenInMacroParameters{
                    .expectedToken = tokenStr,
                    .location = loc});
                break;
            }
            context->m_parseError = true;
        }
        return false;
    }
    Token const& token = AdvanceToken(context);
    if (outToken)
        *outToken = token;
    return true;
}

//
// Preprocessor Conditionals
//

bool InputFile::isSkipping()
{
    // If we are not inside a preprocessor conditional, then don't skip
    Conditional* conditional = m_conditional;
    if (!conditional)
        return false;

    // skip tokens unless the conditional is inside its `true` case
    return conditional->state != Conditional::State::During;
}

// Wrapper for use inside directives
static inline bool isSkipping(PreprocessorDirectiveContext* context)
{
    return getInputFile(context)->isSkipping();
}

// Create a preprocessor conditional
static Conditional* CreateConditional(Preprocessor* /*preprocessor*/)
{
    // TODO(tfoley): allocate these more intelligently (for example,
    // pool them on the `Preprocessor`.
    return new Conditional();
}

static void _setLexerDiagnosticSuppression(InputFile* inputFile, bool shouldSuppressDiagnostics)
{
    if (shouldSuppressDiagnostics)
    {
        inputFile->getLexer()->m_lexerFlags |= kLexerFlag_SuppressDiagnostics;
    }
    else
    {
        inputFile->getLexer()->m_lexerFlags &= ~kLexerFlag_SuppressDiagnostics;
    }
}


static void updateLexerFlagsForConditionals(InputFile* inputFile)
{
    _setLexerDiagnosticSuppression(inputFile, inputFile->isSkipping());
}

/// Start a preprocessor conditional, with an initial enable/disable state.
static void beginConditional(PreprocessorDirectiveContext* context, bool enable)
{
    Preprocessor* preprocessor = context->m_preprocessor;
    InputFile* inputFile = getInputFile(context);

    Conditional* conditional = CreateConditional(preprocessor);

    conditional->ifToken = context->m_directiveToken;

    // Set state of this condition appropriately.
    //
    // Default to the "haven't yet seen a `true` branch" state.
    Conditional::State state = Conditional::State::Before;
    //
    // If we are nested inside a `false` branch of another condition, then
    // we never want to enable, so we act as if we already *saw* the `true` branch.
    //
    if (inputFile->isSkipping())
        state = Conditional::State::After;
    //
    // Otherwise, if our condition was true, then set us to be inside the `true` branch
    else if (enable)
        state = Conditional::State::During;

    conditional->state = state;

    // Push conditional onto the stack
    inputFile->pushConditional(conditional);

    updateLexerFlagsForConditionals(inputFile);
}

//
// Preprocessor Conditional Expressions
//

// Conditional expressions are always of type `int`
typedef int PreprocessorExpressionValue;

// Forward-declaretion
static PreprocessorExpressionValue _parseAndEvaluateExpression(
    PreprocessorDirectiveContext* context);

// Parse a unary (prefix) expression inside of a preprocessor directive.
static PreprocessorExpressionValue ParseAndEvaluateUnaryExpression(
    PreprocessorDirectiveContext* context)
{
    switch (PeekTokenType(context))
    {
    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        GetSink(context)->diagnose(
            Diagnostics::SyntaxErrorInPreprocessorExpression{.location = PeekLoc(context)});
        return 0;
    }

    auto token = AdvanceToken(context);
    switch (token.getTypeTag())
    {
    // handle prefix unary ops
    case TokenType::OpSub:
        return -ParseAndEvaluateUnaryExpression(context);
    case TokenType::OpNot:
        return !ParseAndEvaluateUnaryExpression(context);
    case TokenType::OpBitNot:
        return ~ParseAndEvaluateUnaryExpression(context);

    // handle parenthized sub-expression
    case TokenType::LParent:
        {
            Token leftParen = token;
            PreprocessorExpressionValue value = _parseAndEvaluateExpression(context);
            Expect(
                context,
                TokenType::RParent,
                PreprocessorExpectDiag::TokenInExpression,
                nullptr,
                &leftParen);
            return value;
        }

    case TokenType::IntegerLiteral:
        return stringToInt(token.getLogicalSpelling());

    case TokenType::Identifier:
        {
            if (token.getLogicalSpelling() == "defined")
            {
                // handle `defined(someName)`

                // Possibly parse a `(`
                Token leftParen;
                if (PeekRawTokenType(context) == TokenType::LParent)
                {
                    leftParen = AdvanceRawToken(context);
                }

                // Expect an identifier
                Token nameToken;
                if (!ExpectRaw(
                        context,
                        TokenType::Identifier,
                        PreprocessorExpectDiag::TokenInDefinedExpr,
                        &nameToken))
                {
                    return 0;
                }
                Name* name = nameToken.getName();

                // If we saw an opening `(`, then expect one to close
                if (leftParen)
                {
                    if (!ExpectRaw(
                            context,
                            TokenType::RParent,
                            PreprocessorExpectDiag::TokenInDefinedExpr,
                            nullptr,
                            &leftParen))
                    {
                        return 0;
                    }
                }

                return LookupMacro(context, name) != NULL;
            }
            else if (token.getLogicalSpelling() == "__has_feature")
            {
                // handle `defined(someName)`

                // Possibly parse a `(`
                Token leftParen;
                if (PeekRawTokenType(context) == TokenType::LParent)
                {
                    leftParen = AdvanceRawToken(context);
                }

                // Expect an identifier
                Token nameToken;
                if (!ExpectRaw(
                        context,
                        TokenType::Identifier,
                        PreprocessorExpectDiag::TokenInDefinedExpr,
                        &nameToken))
                {
                    return 0;
                }

                // If we saw an opening `(`, then expect one to close
                if (leftParen)
                {
                    if (!ExpectRaw(
                            context,
                            TokenType::RParent,
                            PreprocessorExpectDiag::TokenInDefinedExpr,
                            nullptr,
                            &leftParen))
                    {
                        return 0;
                    }
                }

                if (nameToken.getLogicalSpelling() == "hlsl_vk_buffer_pointer")
                {
                    return 1;
                }
                return 0;
            }
            // An identifier here means it was not defined as a macro (or
            // it is defined, but as a function-like macro. These should
            // just evaluate to zero (possibly with a warning)
            GetSink(context)->diagnose(Diagnostics::UndefinedIdentifierInPreprocessorExpression{
                .identifier = token.getName()->text,
                .location = token.getLoc()});
            return 0;
        }

    default:
        GetSink(context)->diagnose(
            Diagnostics::SyntaxErrorInPreprocessorExpression{.location = token.getLoc()});
        return 0;
    }
}

// Determine the precedence level of an infix operator
// for use in parsing preprocessor conditionals.
static int GetInfixOpPrecedence(Token const& opToken)
{
    // If token is on another line, it is not part of the
    // expression
    if (opToken.getFlags() & TokenFlag::AtStartOfLine)
        return -1;

    // otherwise we look at the token type to figure
    // out what precedence it should be parse with
    switch (opToken.getTypeTag())
    {
    default:
        // tokens that aren't infix operators should
        // cause us to stop parsing an expression
        return -1;

    case TokenType::OpMul:
        return 10;
    case TokenType::OpDiv:
        return 10;
    case TokenType::OpMod:
        return 10;

    case TokenType::OpAdd:
        return 9;
    case TokenType::OpSub:
        return 9;

    case TokenType::OpLsh:
        return 8;
    case TokenType::OpRsh:
        return 8;

    case TokenType::OpLess:
        return 7;
    case TokenType::OpGreater:
        return 7;
    case TokenType::OpLeq:
        return 7;
    case TokenType::OpGeq:
        return 7;

    case TokenType::OpEql:
        return 6;
    case TokenType::OpNeq:
        return 6;

    case TokenType::OpBitAnd:
        return 5;
    case TokenType::OpBitOr:
        return 4;
    case TokenType::OpBitXor:
        return 3;
    case TokenType::OpAnd:
        return 2;
    case TokenType::OpOr:
        return 1;
    }
};

// Evaluate one infix operation in a preprocessor
// conditional expression
static PreprocessorExpressionValue EvaluateInfixOp(
    PreprocessorDirectiveContext* context,
    Token const& opToken,
    PreprocessorExpressionValue left,
    PreprocessorExpressionValue right)
{
    switch (opToken.getTypeTag())
    {
    default:
        //        SLANG_INTERNAL_ERROR(getSink(preprocessor), opToken);
        return 0;
        break;

    case TokenType::OpMul:
        return left * right;
    case TokenType::OpDiv:
        {
            if (right == 0)
            {
                if (!context->m_parseError)
                {
                    GetSink(context)->diagnose(Diagnostics::DivideByZeroInPreprocessorExpression{
                        .location = opToken.getLoc()});
                }
                return 0;
            }
            return left / right;
        }
    case TokenType::OpMod:
        {
            if (right == 0)
            {
                if (!context->m_parseError)
                {
                    GetSink(context)->diagnose(Diagnostics::DivideByZeroInPreprocessorExpression{
                        .location = opToken.getLoc()});
                }
                return 0;
            }
            return left % right;
        }
    case TokenType::OpAdd:
        return left + right;
    case TokenType::OpSub:
        return left - right;
    case TokenType::OpLsh:
        return left << right;
    case TokenType::OpRsh:
        return left >> right;
    case TokenType::OpLess:
        return left < right ? 1 : 0;
    case TokenType::OpGreater:
        return left > right ? 1 : 0;
    case TokenType::OpLeq:
        return left <= right ? 1 : 0;
    case TokenType::OpGeq:
        return left >= right ? 1 : 0;
    case TokenType::OpEql:
        return left == right ? 1 : 0;
    case TokenType::OpNeq:
        return left != right ? 1 : 0;
    case TokenType::OpBitAnd:
        return left & right;
    case TokenType::OpBitOr:
        return left | right;
    case TokenType::OpBitXor:
        return left ^ right;
    case TokenType::OpAnd:
        return left && right;
    case TokenType::OpOr:
        return left || right;
    }
}

// Parse the rest of an infix preprocessor expression with
// precedence greater than or equal to the given `precedence` argument.
// The value of the left-hand-side expression is provided as
// an argument.
// This is used to form a simple recursive-descent expression parser.
static PreprocessorExpressionValue ParseAndEvaluateInfixExpressionWithPrecedence(
    PreprocessorDirectiveContext* context,
    PreprocessorExpressionValue left,
    int precedence)
{
    for (;;)
    {
        // Look at the next token, and see if it is an operator of
        // high enough precedence to be included in our expression
        Token opToken = PeekToken(context);
        int opPrecedence = GetInfixOpPrecedence(opToken);

        // If it isn't an operator of high enough precedence, we are done.
        if (opPrecedence < precedence)
            break;

        // Otherwise we need to consume the operator token.
        AdvanceToken(context);

        // Next we parse a right-hand-side expression by starting with
        // a unary expression and absorbing and many infix operators
        // as possible with strictly higher precedence than the operator
        // we found above.
        PreprocessorExpressionValue right = ParseAndEvaluateUnaryExpression(context);
        for (;;)
        {
            // Look for an operator token
            Token rightOpToken = PeekToken(context);
            int rightOpPrecedence = GetInfixOpPrecedence(rightOpToken);

            // If no operator was found, or the operator wasn't high
            // enough precedence to fold into the right-hand-side,
            // exit this loop.
            if (rightOpPrecedence <= opPrecedence)
                break;

            // Now invoke the parser recursively, passing in our
            // existing right-hand side to form an even larger one.
            right =
                ParseAndEvaluateInfixExpressionWithPrecedence(context, right, rightOpPrecedence);
        }

        // Now combine the left- and right-hand sides using
        // the operator we found above.
        left = EvaluateInfixOp(context, opToken, left, right);
    }
    return left;
}

/// Parse a complete (infix) preprocessor expression, and return its value
static PreprocessorExpressionValue _parseAndEvaluateExpression(
    PreprocessorDirectiveContext* context)
{
    // First read in the left-hand side (or the whole expression in the unary case)
    PreprocessorExpressionValue value = ParseAndEvaluateUnaryExpression(context);

    // Try to read in trailing infix operators with correct precedence
    return ParseAndEvaluateInfixExpressionWithPrecedence(context, value, 0);
}
/// Parse a preprocessor expression, or skip it if we are in a disabled conditional
static PreprocessorExpressionValue _skipOrParseAndEvaluateExpression(
    PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputFile(context);

    // If we are skipping, we want to ignore the expression (including
    // anything in it that would lead to a failure in parsing).
    //
    // We can simply treat the expression as `0` in this case, since its
    // value won't actually matter.
    //
    if (inputStream->isSkipping())
    {
        // Consume everything until the end of the line
        SkipToEndOfLine(context);
        return 0;
    }

    // Otherwise, we will need to parse an expression and return
    // its evaluated value.
    //
    return _parseAndEvaluateExpression(context);
}

// Handle a `#if` directive
static void HandleIfDirective(PreprocessorDirectiveContext* context)
{
    // Read a preprocessor expression (if not skipping), and begin a conditional
    // based on the value of that expression.
    //
    PreprocessorExpressionValue value = _skipOrParseAndEvaluateExpression(context);
    beginConditional(context, value != 0);
}

// Handle a `#ifdef` directive
static void HandleIfDefDirective(PreprocessorDirectiveContext* context)
{
    // Expect a raw identifier, so we can check if it is defined
    Token nameToken;
    if (!ExpectRaw(
            context,
            TokenType::Identifier,
            PreprocessorExpectDiag::TokenInDirective,
            &nameToken))
        return;
    Name* name = nameToken.getName();

    // Check if the name is defined.
    beginConditional(context, LookupMacro(context, name) != NULL);
}

// Handle a `#ifndef` directive
static void HandleIfNDefDirective(PreprocessorDirectiveContext* context)
{
    // Expect a raw identifier, so we can check if it is defined
    Token nameToken;
    if (!ExpectRaw(
            context,
            TokenType::Identifier,
            PreprocessorExpectDiag::TokenInDirective,
            &nameToken))
        return;
    Name* name = nameToken.getName();

    // Check if the name is defined.
    beginConditional(context, LookupMacro(context, name) == NULL);
}

// Handle a `#else` directive
static void HandleElseDirective(PreprocessorDirectiveContext* context)
{
    InputFile* inputFile = getInputFile(context);
    SLANG_ASSERT(inputFile);

    // if we aren't inside a conditional, then error
    Conditional* conditional = inputFile->getInnerMostConditional();
    if (!conditional)
    {
        GetSink(context)->diagnose(Diagnostics::DirectiveWithoutIf{
            .directive = GetDirectiveName(context),
            .location = GetDirectiveLoc(context)});
        return;
    }

    // if we've already seen a `#else`, then it is an error
    if (conditional->elseToken)
    {
        GetSink(context)->diagnose(Diagnostics::DirectiveAfterElse{
            .directive = GetDirectiveName(context),
            .elseDirective = conditional->elseToken.getLogicalSpelling(),
            .location = GetDirectiveLoc(context),
            .elseLoc = conditional->elseToken.getLoc()});
        return;
    }
    conditional->elseToken = context->m_directiveToken;

    switch (conditional->state)
    {
    case Conditional::State::Before:
        conditional->state = Conditional::State::During;
        break;

    case Conditional::State::During:
        conditional->state = Conditional::State::After;
        break;

    default:
        break;
    }

    updateLexerFlagsForConditionals(inputFile);
}

// Handle a `#elif` directive
static void HandleElifDirective(PreprocessorDirectiveContext* context)
{
    // Need to grab current input stream *before* we try to parse
    // the conditional expression.
    InputFile* inputFile = getInputFile(context);
    SLANG_ASSERT(inputFile);

    // HACK(tfoley): handle an empty `elif` like an `else` directive
    //
    // This is the behavior expected by at least one input program.
    // We will eventually want to be pedantic about this.
    switch (PeekRawTokenType(context))
    {
    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        GetSink(context)->diagnose(Diagnostics::DirectiveExpectsExpression{
            .directive = GetDirectiveName(context),
            .location = GetDirectiveLoc(context)});
        HandleElseDirective(context);
        return;
    }

    // if we aren't inside a conditional, then error
    Conditional* conditional = inputFile->getInnerMostConditional();
    if (!conditional)
    {
        GetSink(context)->diagnose(Diagnostics::DirectiveWithoutIf{
            .directive = GetDirectiveName(context),
            .location = GetDirectiveLoc(context)});
        return;
    }

    // if we've already seen a `#else`, then it is an error
    if (conditional->elseToken)
    {
        GetSink(context)->diagnose(Diagnostics::DirectiveAfterElse{
            .directive = GetDirectiveName(context),
            .elseDirective = conditional->elseToken.getLogicalSpelling(),
            .location = GetDirectiveLoc(context),
            .elseLoc = conditional->elseToken.getLoc()});
        return;
    }

    switch (conditional->state)
    {
    case Conditional::State::Before:
        {
            // Only evaluate the expression if we are in the before state.
            const PreprocessorExpressionValue value = _parseAndEvaluateExpression(context);
            if (value)
            {
                conditional->state = Conditional::State::During;
            }
            break;
        }
    case Conditional::State::During:
        {
            // Consume to end of line, ignoring expression
            SkipToEndOfLine(context);
            conditional->state = Conditional::State::After;
            break;
        }
    default:
        {
            // Consume to end of line, ignoring expression
            SkipToEndOfLine(context);
            break;
        }
    }

    updateLexerFlagsForConditionals(inputFile);
}

// Handle a `#endif` directive
static void HandleEndIfDirective(PreprocessorDirectiveContext* context)
{
    InputFile* inputFile = getInputFile(context);
    SLANG_ASSERT(inputFile);

    // if we aren't inside a conditional, then error
    Conditional* conditional = inputFile->getInnerMostConditional();
    if (!conditional)
    {
        GetSink(context)->diagnose(Diagnostics::DirectiveWithoutIf{
            .directive = GetDirectiveName(context),
            .location = GetDirectiveLoc(context)});
        return;
    }

    inputFile->popConditional();

    updateLexerFlagsForConditionals(inputFile);
}

// Helper routine to check that we find the end of a directive where
// we expect it.
//
// Most directives do not need to call this directly, since we have
// a catch-all case in the main `HandleDirective()` function.
// The `#include` case will call it directly to avoid complications
// when it switches the input stream.
static void expectEndOfDirective(PreprocessorDirectiveContext* context)
{
    if (context->m_haveDoneEndOfDirectiveChecks)
        return;

    context->m_haveDoneEndOfDirectiveChecks = true;

    if (!IsEndOfLine(context))
    {
        // If we already saw a previous parse error, then don't
        // emit another one for the same directive.
        if (!context->m_parseError)
        {
            GetSink(context)->diagnose(Diagnostics::UnexpectedTokensAfterDirective{
                .directive = GetDirectiveName(context),
                .location = PeekLoc(context)});
        }
        SkipToEndOfLine(context);
    }

    // Clear out the end-of-line token
    AdvanceRawToken(context);
}

/// Read a file in the context of handling a preprocessor directive
static SlangResult readFile(
    PreprocessorDirectiveContext* context,
    String const& path,
    ISlangBlob** outBlob)
{
    // The actual file loading will be handled by the file system
    // associated with the parent linkage.
    //
    auto fileSystemExt = context->m_preprocessor->fileSystem;
    SLANG_RETURN_ON_FAIL(fileSystemExt->loadFile(path.getBuffer(), outBlob));

    return SLANG_OK;
}

void Preprocessor::pushInputFile(InputFile* inputFile, SourceLoc loc, String fileIdentity)
{
    if (m_currentInputFile)
    {
        SourceView* sourceView = m_currentInputFile->getLexer()->m_sourceView;
        SourceLoc::RawValue offset = SourceRange(sourceView->getLastSegment().begin, loc).getSize();
        absoluteSourceLocCounter += offset;
    }

    SourceView* sourceView = inputFile->getLexer()->m_sourceView;
    sourceView->setAbsoluteLocationBase(absoluteSourceLocCounter);

    inputFile->m_parent = m_currentInputFile;
    m_currentInputFile = inputFile;
    includedFiles.add(fileIdentity);
}

// Handle a `#include` directive
static void HandleIncludeDirective(PreprocessorDirectiveContext* context)
{
    // Consider `#include<dir/file.h>`. Its operand must be recognized as one header name,
    // even without whitespace after `include`. We select that mode only for the operand's
    // first raw token. If that token names a function-like macro, its arguments still
    // need normal recognition: `<` in `SELECT(1 < 2, "file.h")` is an operator.
    AdvanceRawToken(context);
    auto lexer = getInputFile(context)->getLexer();
    lexer->setMode(LexerMode::ExpectingAngleBracketHeaderName);
    PeekRawToken(context);
    lexer->setMode(LexerMode::Normal);
    auto operandType = PeekTokenType(context);

    Token pathToken;
    IncludeSystem::Mode includeMode = IncludeSystem::Mode::Quote;
    String path;
    if (operandType == TokenType::AngleBracketHeaderName)
    {
        // Physical angle-bracket operands preserve spaces and comment-like text
        // inside the header name instead of interpreting that text as trivia.
        Expect(
            context,
            TokenType::AngleBracketHeaderName,
            PreprocessorExpectDiag::TokenInDirective,
            &pathToken);
        path = getFileNameTokenValue(pathToken);
        includeMode = IncludeSystem::Mode::System;
    }
    else if (operandType == TokenType::OpLess)
    {
        // Macro expansion can supply a header as several ordinary tokens. We
        // combine their logical spellings and preserve separating whitespace.
        // Physical operands already took the `AngleBracketHeaderName` case above.
        StringBuilder pathSB;
        Expect(context, TokenType::OpLess, PreprocessorExpectDiag::TokenInDirective, &pathToken);
        while (!IsEndOfLine(context))
        {
            if (PeekTokenType(context) == TokenType::OpGreater)
                break;
            auto pathPart = AdvanceToken(context);
            if (pathPart.getFlags() & TokenFlag::AfterWhitespace)
                pathSB.appendChar(' ');
            pathSB << pathPart.getLogicalSpelling();
        }
        if (!Expect(context, TokenType::OpGreater, PreprocessorExpectDiag::TokenInDirective))
            return;
        path = pathSB.produceString();
        includeMode = IncludeSystem::Mode::System;
    }
    else
    {
        if (!Expect(
                context,
                TokenType::StringLiteral,
                PreprocessorExpectDiag::TokenInDirective,
                &pathToken))
            return;
        path = getFileNameTokenValue(pathToken);
    }

    auto directiveLoc = GetDirectiveLoc(context);

    PathInfo includedFromPathInfo = context->m_preprocessor->getSourceManager()->getPathInfo(
        directiveLoc,
        SourceLocType::Actual);

    IncludeSystem* includeSystem = context->m_preprocessor->includeSystem;
    if (!includeSystem)
    {
        GetSink(context)->diagnose(
            Diagnostics::IncludeFailed{.path = path, .location = pathToken.getLoc()});
        GetSink(context)->diagnose(
            Diagnostics::NoIncludeHandlerSpecified{.location = pathToken.getLoc()});
        return;
    }

    /* Find the path relative to the foundPath */
    PathInfo filePathInfo;
    if (SLANG_FAILED(
            includeSystem
                ->findFile(path, includedFromPathInfo.foundPath, filePathInfo, includeMode)))
    {
        GetSink(context)->diagnose(
            Diagnostics::IncludeFailed{.path = path, .location = pathToken.getLoc()});
        return;
    }

    // We must have a uniqueIdentity to be compare
    if (!filePathInfo.hasUniqueIdentity())
    {
        GetSink(context)->diagnose(
            Diagnostics::NoUniqueIdentity{.path = path, .location = pathToken.getLoc()});
        return;
    }

    reportIncludeFileForContentAssist(context->m_preprocessor, pathToken, filePathInfo.foundPath);

    // Do all checking related to the end of this directive before we push a new stream,
    // just to avoid complications where that check would need to deal with
    // a switch of input stream
    expectEndOfDirective(context);

    // Check whether we've previously included this file and seen a `#pragma once` directive
    if (context->m_preprocessor->pragmaOnceUniqueIdentities.contains(filePathInfo.uniqueIdentity))
    {
        return;
    }

    // Simplify the path
    filePathInfo.foundPath = includeSystem->simplifyPath(filePathInfo.foundPath);

    // Push the new file onto our stack of input streams
    // TODO(tfoley): check if we have made our include stack too deep
    auto sourceManager = context->m_preprocessor->getSourceManager();

    // See if this an already loaded source file
    SourceFile* sourceFile = sourceManager->findSourceFileRecursively(filePathInfo.uniqueIdentity);
    // If not create a new one, and add to the list of known source files
    if (!sourceFile)
    {
        ComPtr<ISlangBlob> foundSourceBlob;
        if (SLANG_FAILED(readFile(context, filePathInfo.foundPath, foundSourceBlob.writeRef())))
        {
            GetSink(context)->diagnose(
                Diagnostics::IncludeFailed{.path = path, .location = pathToken.getLoc()});
            return;
        }

        sourceFile = sourceManager->createSourceFileWithBlob(filePathInfo, foundSourceBlob);
        sourceManager->addSourceFile(filePathInfo.uniqueIdentity, sourceFile);
    }

    auto fileIdentity = sourceFile->getPathInfo().getMostUniqueIdentity();
    if (context->m_preprocessor->includedFiles.contains(fileIdentity))
    {
        // This file has already been included, we should diagnose an error and return.
        GetSink(context)->diagnose(Diagnostics::CyclicInclude{
            .path = pathToken.getLogicalSpelling(),
            .location = pathToken.getLoc()});
        return;
    }

    // If we are running the preprocessor as part of compiling a
    // specific module, then we must keep track of the file we've
    // read as yet another file that the module will depend on.
    //
    if (auto handler = context->m_preprocessor->handler)
    {
        handler->handleFileDependency(sourceFile);
    }

    // This is a new parse (even if it's a pre-existing source file), so create a new SourceView
    SourceView* sourceView =
        sourceManager->createSourceView(sourceFile, &filePathInfo, directiveLoc);

    InputFile* inputFile = new InputFile(context->m_preprocessor, sourceView);

    context->m_preprocessor->pushInputFile(inputFile, directiveLoc, fileIdentity);
}

static void _parseMacroOps(
    Preprocessor* preprocessor,
    MacroDefinition* macro,
    Dictionary<Name*, Index> const& mapParamNameToIndex)
{
    // Scan through the tokens to recognize the "ops" that make up
    // the macro body.
    //
    Index spanBeginIndex = 0;
    Index cursor = 0;
    for (;;)
    {
        Index spanEndIndex = cursor;
        Index tokenIndex = cursor++;
        Token const& token = macro->tokens.getTokens()[tokenIndex];
        MacroDefinition::Op newOp;
        switch (token.getTypeTag())
        {
        default:
            // Most tokens just continue our current span.
            continue;

        case TokenType::Identifier:
            {
                auto paramName = token.getName();
                Index paramIndex = -1;
                if (!mapParamNameToIndex.tryGetValue(paramName, paramIndex))
                {
                    continue;
                }

                newOp.opcode = MacroDefinition::Opcode::ExpandedParam;
                newOp.index0 = tokenIndex;
                newOp.index1 = paramIndex;
            }
            break;

        case TokenType::Pound:
            {
                auto paramNameTokenIndex = cursor;
                auto paramNameToken = macro->tokens.getTokens()[paramNameTokenIndex];
                if (paramNameToken.getTypeTag() != TokenType::Identifier)
                {
                    GetSink(preprocessor)
                        ->diagnose(Diagnostics::ExpectedMacroParameterAfterStringize{
                            .location = token.getLoc()});
                    continue;
                }
                auto paramName = paramNameToken.getName();
                Index paramIndex = -1;
                if (!mapParamNameToIndex.tryGetValue(paramName, paramIndex))
                {
                    GetSink(preprocessor)
                        ->diagnose(Diagnostics::ExpectedMacroParameterAfterStringize{
                            .location = token.getLoc()});
                    continue;
                }

                cursor++;

                newOp.opcode = MacroDefinition::Opcode::StringizedParam;
                newOp.index0 = tokenIndex;
                newOp.index1 = paramIndex;
            }
            break;

        case TokenType::PoundPound:
            if (macro->ops.getCount() == 0 && (spanBeginIndex == spanEndIndex))
            {
                GetSink(preprocessor)
                    ->diagnose(Diagnostics::TokenPasteAtStart{.location = token.getLoc()});
                continue;
            }

            if (macro->tokens.getTokens()[cursor].getTypeTag() == TokenType::EndOfFile)
            {
                GetSink(preprocessor)
                    ->diagnose(Diagnostics::TokenPasteAtEnd{.location = token.getLoc()});
                continue;
            }

            newOp.opcode = MacroDefinition::Opcode::TokenPaste;
            newOp.index0 = tokenIndex;
            newOp.index1 = 0;

            // Okay, we need to do something here!

            break;

        case TokenType::EndOfFile:
            break;
        }

        if (spanBeginIndex != spanEndIndex ||
            ((token.getTypeTag() == TokenType::EndOfFile) && (macro->ops.getCount() == 0)))
        {
            MacroDefinition::Op spanOp;
            spanOp.opcode = MacroDefinition::Opcode::RawSpan;
            spanOp.index0 = spanBeginIndex;
            spanOp.index1 = spanEndIndex;
            macro->ops.add(spanOp);
        }
        if (token.getTypeTag() == TokenType::EndOfFile)
            break;

        macro->ops.add(newOp);
        spanBeginIndex = cursor;
    }

    Index opCount = macro->ops.getCount();
    SLANG_ASSERT(opCount != 0);
    for (Index i = 1; i < opCount - 1; ++i)
    {
        if (macro->ops[i].opcode == MacroDefinition::Opcode::TokenPaste)
        {
            if (macro->ops[i - 1].opcode == MacroDefinition::Opcode::ExpandedParam)
                macro->ops[i - 1].opcode = MacroDefinition::Opcode::UnexpandedParam;
            if (macro->ops[i + 1].opcode == MacroDefinition::Opcode::ExpandedParam)
                macro->ops[i + 1].opcode = MacroDefinition::Opcode::UnexpandedParam;
        }
    }
}

// Handle a `#define` directive
static void HandleDefineDirective(PreprocessorDirectiveContext* context)
{
    Token nameToken;
    if (!ExpectRaw(
            context,
            TokenType::Identifier,
            PreprocessorExpectDiag::TokenInDirective,
            &nameToken))
        return;
    Name* name = nameToken.getName();

    MacroDefinition* oldMacro = LookupMacro(&context->m_preprocessor->globalEnv, name);
    if (oldMacro)
    {
        auto sink = GetSink(context);

        if (oldMacro->isBuiltin())
        {
            sink->diagnose(Diagnostics::BuiltinMacroRedefinition{
                .name = name->text,
                .location = nameToken.getLoc()});
        }
        else
        {
            sink->diagnose(Diagnostics::MacroRedefinition{
                .name = name,
                .location = nameToken.getLoc(),
                .originalLocation = oldMacro->getLoc()});
        }

        delete oldMacro;
    }

    MacroDefinition* macro = new MacroDefinition(context->m_preprocessor->getTokenPool());

    Dictionary<Name*, Index> mapParamNameToIndex;

    // If macro name is immediately followed (with no space) by `(`,
    // then we have a function-like macro
    auto maybeOpenParen = PeekRawToken(context);
    if (maybeOpenParen.getTypeTag() == TokenType::LParent &&
        !(maybeOpenParen.getFlags() & TokenFlag::AfterWhitespace))
    {
        // This is a function-like macro, so we need to remember that
        // and start capturing parameters
        macro->flavor = MacroDefinition::Flavor::FunctionLike;

        AdvanceRawToken(context);

        // If there are any parameters, parse them
        if (PeekRawTokenType(context) != TokenType::RParent)
        {
            for (;;)
            {
                // A macro parameter should follow one of three shapes:
                //
                //      NAME
                //      NAME...
                //      ...
                //
                // If we don't see an ellipsis ahead, we know we ought
                // to find one of the two cases that starts with an
                // identifier.
                //
                Token paramNameToken;
                if (PeekRawTokenType(context) != TokenType::Ellipsis)
                {
                    if (!ExpectRaw(
                            context,
                            TokenType::Identifier,
                            PreprocessorExpectDiag::TokenInMacroParams,
                            &paramNameToken))
                        break;
                }

                // Whether or not a name was seen, we allow an ellipsis
                // to indicate a variadic macro parameter.
                //
                // Note: a variadic parameter, if any, should always be
                // the last parameter of a macro, but we do not enforce
                // that requirement here.
                //
                Token ellipsisToken;
                MacroDefinition::Param param;
                if (PeekRawTokenType(context) == TokenType::Ellipsis)
                {
                    ellipsisToken = AdvanceRawToken(context);
                    param.isVariadic = true;
                }

                if (paramNameToken)
                {
                    // If we read an explicit name for the parameter, then we can use
                    // that name directly.
                    //
                    param.nameLoc.name = paramNameToken.getName();
                    param.nameLoc.loc = paramNameToken.getLoc();
                }
                else
                {
                    // If an explicit name was not read for the parameter, we *must*
                    // have an unnamed variadic parameter. We know this because the
                    // only case where the logic above doesn't require a name to
                    // be read is when it already sees an ellipsis ahead.
                    //
                    SLANG_ASSERT(bool(ellipsisToken));

                    // Any unnamed variadic parameter is treated as one named `__VA_ARGS__`
                    //
                    param.nameLoc.name =
                        context->m_preprocessor->getNamePool()->getName("__VA_ARGS__");
                    param.nameLoc.loc = ellipsisToken.getLoc();
                }

                // TODO(tfoley): The C standard seems to disallow certain identifiers
                // (e.g., `defined` and `__VA_ARGS__`) from being used as the names
                // of user-defined macros or macro parameters. This choice seemingly
                // supports implementation flexibility in how the special meanings of
                // those identifiers are handled.
                //
                // We could consider issuing diagnostics for cases where a macro or parameter
                // uses such names, or we could simply provide guarantees about what those
                // names *do* in the context of the Slang preprocessor.

                // Add the parameter to the macro being deifned
                auto paramIndex = macro->params.getCount();
                macro->params.add(param);

                auto paramName = param.nameLoc.name;
                if (mapParamNameToIndex.containsKey(paramName))
                {
                    GetSink(context)->diagnose(Diagnostics::DuplicateMacroParameterName{
                        .name = paramName->text,
                        .location = param.nameLoc.loc});
                }
                else
                {
                    mapParamNameToIndex[paramName] = paramIndex;
                }


                // If we see `)` then we are done with arguments
                if (PeekRawTokenType(context) == TokenType::RParent)
                    break;

                ExpectRaw(context, TokenType::Comma, PreprocessorExpectDiag::TokenInMacroParams);
            }
        }

        ExpectRaw(context, TokenType::RParent, PreprocessorExpectDiag::TokenInMacroParams);

        // Once we have parsed the macro parameters, we can perform the additional validation
        // step of checking that any parameters before the last parameter are not variadic.
        //
        Index lastParamIndex = macro->params.getCount() - 1;
        for (Index i = 0; i < lastParamIndex; ++i)
        {
            auto& param = macro->params[i];
            if (!param.isVariadic)
                continue;

            GetSink(context)->diagnose(
                Diagnostics::VariadicMacroParameterMustBeLast{.location = param.nameLoc.loc});

            // As a precaution, we will unmark the variadic-ness of the parameter, so that
            // logic downstream from this step doesn't have to deal with the possibility
            // of a variadic parameter in the middle of the parameter list.
            //
            param.isVariadic = false;
        }
    }
    else
    {
        macro->flavor = MacroDefinition::Flavor::ObjectLike;
    }

    macro->nameAndLoc = NameLoc(nameToken);

    context->m_preprocessor->globalEnv.macros[name] = macro;

    // consume tokens until end-of-line
    for (;;)
    {
        Token token = PeekRawToken(context);
        switch (token.getTypeTag())
        {
        default:
            // In the ordinary case, we just add the token to the definition,
            // and keep consuming more tokens.
            AdvanceRawToken(context);
            macro->tokens.add(token);
            continue;

        case TokenType::EndOfFile:
        case TokenType::EndOfDirective:
            // The end of the current line/file ends the directive, and serves
            // as the end-of-file marker for the macro's definition as well.
            //
            token = context->m_preprocessor->getTokenPool()->createEndOfFile(
                token.getLoc(),
                token.getFlags());
            macro->tokens.add(token);
            break;
        }
        break;
    }

    _parseMacroOps(context->m_preprocessor, macro, mapParamNameToIndex);

    reportMacroDefinitionForContentAssist(context->m_preprocessor, macro);
}

// Handle a `#undef` directive
static void HandleUndefDirective(PreprocessorDirectiveContext* context)
{
    Token nameToken;
    if (!ExpectRaw(
            context,
            TokenType::Identifier,
            PreprocessorExpectDiag::TokenInDirective,
            &nameToken))
        return;
    Name* name = nameToken.getName();

    Environment* env = &context->m_preprocessor->globalEnv;
    MacroDefinition* macro = LookupMacro(env, name);
    if (macro != NULL)
    {
        // name was defined, so remove it
        env->macros.remove(name);

        delete macro;
    }
    else
    {
        // name wasn't defined
        GetSink(context)->diagnose(
            Diagnostics::MacroNotDefined{.name = name->text, .location = nameToken.getLoc()});
    }
}

static String _readDirectiveMessage(PreprocessorDirectiveContext* context)
{
    StringBuilder result;

    while (!IsEndOfLine(context))
    {
        Token token = AdvanceRawToken(context);
        if (token.getFlags() & TokenFlag::AfterWhitespace)
        {
            if (result.getLength() != 0)
            {
                result.append(" ");
            }
        }
        result.append(token.getLogicalSpelling());
    }

    return result;
}

// Handle a `#warning` directive
static void HandleWarningDirective(PreprocessorDirectiveContext* context)
{
    _setLexerDiagnosticSuppression(getInputFile(context), true);

    // Consume the directive
    AdvanceRawToken(context);

    // Read the message.
    String message = _readDirectiveMessage(context);

    _setLexerDiagnosticSuppression(getInputFile(context), false);

    // Report the custom error.
    GetSink(context)->diagnose(
        Diagnostics::UserDefinedWarning{.message = message, .location = GetDirectiveLoc(context)});
}

// Handle a `#error` directive
static void HandleErrorDirective(PreprocessorDirectiveContext* context)
{
    _setLexerDiagnosticSuppression(getInputFile(context), true);

    // Consume the directive
    AdvanceRawToken(context);

    // Read the message.
    String message = _readDirectiveMessage(context);

    _setLexerDiagnosticSuppression(getInputFile(context), false);

    // Report the custom error.
    GetSink(context)->diagnose(
        Diagnostics::UserDefinedError{.message = message, .location = GetDirectiveLoc(context)});
}

static void _handleDefaultLineDirective(PreprocessorDirectiveContext* context)
{
    SourceLoc directiveLoc = GetDirectiveLoc(context);
    auto inputStream = getInputFile(context);
    auto sourceView = inputStream->getLexer()->m_sourceView;
    sourceView->addDefaultLineDirective(directiveLoc);
}

static void _diagnoseInvalidLineDirective(PreprocessorDirectiveContext* context)
{
    GetSink(context)->diagnose(Diagnostics::Expected2TokensInPreprocessorDirective{
        .token1 = TokenTypeToString(TokenType::IntegerLiteral),
        .token2 = "default",
        .directive = GetDirectiveName(context),
        .location = PeekLoc(context)});
    context->m_parseError = true;
}

// Handle a `#line` directive
static void HandleLineDirective(PreprocessorDirectiveContext* context)
{
    auto inputStream = getInputFile(context);

    int line = 0;

    SourceLoc directiveLoc = GetDirectiveLoc(context);

    switch (PeekTokenType(context))
    {
    case TokenType::IntegerLiteral:
        line = stringToInt(AdvanceToken(context).getLogicalSpelling());
        break;

    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        // `#line`
        _handleDefaultLineDirective(context);
        return;

    case TokenType::Identifier:
        if (PeekToken(context).getLogicalSpelling() == "default")
        {
            AdvanceToken(context);
            _handleDefaultLineDirective(context);
            return;
        }
        [[fallthrough]];
    default:
        _diagnoseInvalidLineDirective(context);
        return;
    }

    auto sourceManager = context->m_preprocessor->getSourceManager();

    String file;
    switch (PeekTokenType(context))
    {
    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        file = sourceManager->getPathInfo(directiveLoc).foundPath;
        break;

    case TokenType::StringLiteral:
        file = getStringLiteralTokenValue(
            AdvanceToken(context).as<StringLiteralToken>(),
            GetSink(context));
        break;

    case TokenType::IntegerLiteral:
        // Note(tfoley): GLSL allows the "source string" to be indicated by an integer
        // TODO(tfoley): Figure out a better way to handle this, if it matters
        file = AdvanceToken(context).getLogicalSpelling();
        break;

    default:
        Expect(context, TokenType::StringLiteral, PreprocessorExpectDiag::TokenInDirective);
        return;
    }

    auto sourceView = inputStream->getLexer()->m_sourceView;
    sourceView->addLineDirective(directiveLoc, file, line);
}

#define SLANG_PRAGMA_DIRECTIVE_CALLBACK(NAME) \
    void NAME(PreprocessorDirectiveContext* context, Token subDirectiveToken)

// Callback interface used by `#pragma` directives
typedef SLANG_PRAGMA_DIRECTIVE_CALLBACK((*PragmaDirectiveCallback));

SLANG_PRAGMA_DIRECTIVE_CALLBACK(handleUnknownPragmaDirective)
{
    GetSink(context)->diagnose(Diagnostics::UnknownPragmaDirectiveIgnored{
        .directive = subDirectiveToken.getName()->text,
        .location = subDirectiveToken.getLoc()});
    SkipToEndOfLine(context);
    return;
}

SLANG_PRAGMA_DIRECTIVE_CALLBACK(handlePragmaOnceDirective)
{
    // We need to identify the path of the file we are preprocessing,
    // so that we can avoid including it again.
    //
    // We are using the 'uniqueIdentity' as determined by the ISlangFileSystemEx interface to
    // determine file identities.

    auto directiveLoc = GetDirectiveLoc(context);
    auto issuedFromPathInfo = context->m_preprocessor->getSourceManager()->getPathInfo(
        directiveLoc,
        SourceLocType::Actual);

    // Must have uniqueIdentity for a #pragma once to work
    if (!issuedFromPathInfo.hasUniqueIdentity())
    {
        GetSink(context)->diagnose(
            Diagnostics::PragmaOnceIgnored{.location = subDirectiveToken.getLoc()});
        return;
    }

    context->m_preprocessor->pragmaOnceUniqueIdentities.add(issuedFromPathInfo.uniqueIdentity);
}

SLANG_PRAGMA_DIRECTIVE_CALLBACK(handlePragmaWarningDirective)
{
    auto directiveLoc = GetDirectiveLoc(context);
    SLANG_UNUSED(subDirectiveToken)
    SLANG_UNUSED(directiveLoc);
    if (PeekTokenType(context) != TokenType::LParent)
    {
        GetSink(context)->diagnose(Diagnostics::SyntaxError{.location = PeekLoc(context)});
        return;
    }
    AdvanceToken(context);
    Token tk = PeekToken(context);
    auto finish = [&]() -> void { SkipToEndOfLine(context); };
    if (tk.getTypeTag() == TokenType::Identifier)
    {
        // #pragma warning (push)
        if (tk.getLogicalSpelling() == "push")
        {
            AdvanceToken(context);
            context->m_preprocessor->warningStateTracker->addPragmaPush(tk.getLoc());
        }
        // #pragma warning (pop)
        else if (tk.getLogicalSpelling() == "pop")
        {
            AdvanceToken(context);
            context->m_preprocessor->warningStateTracker->addPragmaPop(
                tk.getLoc(),
                GetSink(context));
        }
        else
        {
            // #pragma warning (spec : id-list [; ...]), examples:
            // (disable : 123) : disables 123
            // (disable : 1 2 ; error 4 5 6) disables 1, then disables 2, then errors 4, ...
            // (disable : 1 ; default : 1) disables 1, then defaults 1
            // Parse a list of 'specifier : id-list', separated by ';'
            while (true)
            {
                // Read the specifier
                // We need the raw token location because if the token is a #definition,
                // `PeekToken().getLoc()` would be where the definition is, not the invocation.
                // `PeekRawToken().getLoc()` is where the invocation of the macro is located:
                // Example:
                // #define SPEC suppress // (a)
                // #pragma warning (SPEC : 12) (b)
                // Here the raw token is 'SPEC' located at its invocation on line (b)
                // and the token is 'suppress' located at the macro definition on line (a)
                // The #pragma warning should take effect from line (b), not line (a),
                // So we need the raw token location.
                SourceLoc specifierLocation = PeekRawToken(context).getLoc();
                Token id;
                if (PeekTokenType(context) != TokenType::Identifier)
                {
                    GetSink(context)->diagnose(
                        Diagnostics::SyntaxError{.location = specifierLocation});
                    return finish();
                }
                id = AdvanceToken(context);
                PragmaWarningSpecifier specifier;
                SourceLoc nextLineEnd = {}; // Needed for suppress
                if (id.getLogicalSpelling() == "default")
                {
                    specifier = PragmaWarningSpecifier::Default;
                }
                else if (id.getLogicalSpelling() == "disable")
                {
                    specifier = PragmaWarningSpecifier::Disable;
                }
                else if (id.getLogicalSpelling() == "error")
                {
                    specifier = PragmaWarningSpecifier::Error;
                }
                else if (id.getLogicalSpelling() == "once")
                {
                    specifier = PragmaWarningSpecifier::Once;
                }
                else if (id.getLogicalSpelling() == "suppress")
                {
                    specifier = PragmaWarningSpecifier::Suppress;
                    // We need to start from `subDirectiveToken.getLoc()` because the next tokens
                    // might be macro invocations, and located before this #pragma warning line.
                    nextLineEnd = FindNextEndOfLine(context, specifierLocation, 2);
                    if (!nextLineEnd.isValid())
                    {
                        GetSink(context)->diagnose(
                            Diagnostics::PragmaWarningSuppressCannotIdentifyNextLine{
                                .location = specifierLocation});
                        return finish();
                    }
                }
                else
                {
                    GetSink(context)->diagnose(Diagnostics::PragmaWarningUnknownSpecifier{
                        .specifier = id.getLogicalSpelling(),
                        .location = specifierLocation});
                    return finish();
                }
                if (PeekTokenType(context) != TokenType::Colon)
                {
                    GetSink(context)->diagnose(
                        Diagnostics::SyntaxError{.location = PeekLoc(context)});
                    return finish();
                }
                AdvanceToken(context);
                // Read the id list
                while (true)
                {
                    // Same logic as for the specifierLocation
                    SourceLoc idLocation = PeekRawToken(context).getLoc();
                    Token warningNumberToken = PeekToken(context);
                    if (warningNumberToken.getTypeTag() == TokenType::IntegerLiteral)
                    {
                        AdvanceToken(context);
                        int warningNumber = stringToInt(warningNumberToken.getLogicalSpelling());
                        context->m_preprocessor->warningStateTracker->addEntry(
                            idLocation,
                            nextLineEnd,
                            warningNumber,
                            specifier,
                            GetSink(context));
                    }
                    else
                    {
                        break;
                    }
                }
                SourceLoc endLoc = PeekRawToken(context).getLoc();
                Token end = PeekToken(context);
                if (end.getTypeTag() == TokenType::Semicolon)
                {
                    // We need to parse the next 'spec : id-list'
                    AdvanceToken(context);
                    continue;
                }
                else if (end.getTypeTag() == TokenType::RParent)
                {
                    break;
                }
                else
                {
                    GetSink(context)->diagnose(Diagnostics::UnexpectedToken{
                        .tokenType = end.getLogicalSpelling(),
                        .location = endLoc});
                    return finish();
                }
            }
        }
    }
    else
    {
        GetSink(context)->diagnose(Diagnostics::SyntaxError{.location = tk.getLoc()});
        return finish();
    }
    if (PeekTokenType(context) != TokenType::RParent)
    {
        GetSink(context)->diagnose(Diagnostics::SyntaxError{.location = PeekLoc(context)});
        return;
    }
    AdvanceToken(context);
}

// Information about a specific `#pragma` directive
struct PragmaDirective
{
    // name of the directive
    char const* name;

    // Callback to handle the directive
    PragmaDirectiveCallback callback;
};

// A simple array of all the  `#pragma` directives we know how to handle.
static const PragmaDirective kPragmaDirectives[] = {
    {"once", &handlePragmaOnceDirective},

    {"warning", &handlePragmaWarningDirective},

    {NULL, NULL},
};

static const PragmaDirective kUnknownPragmaDirective = {
    NULL,
    &handleUnknownPragmaDirective,
};

// Look up the `#pragma` directive with the given name.
static PragmaDirective const* findPragmaDirective(String const& name)
{
    char const* nameStr = name.getBuffer();
    for (int ii = 0; kPragmaDirectives[ii].name; ++ii)
    {
        if (strcmp(kPragmaDirectives[ii].name, nameStr) != 0)
            continue;

        return &kPragmaDirectives[ii];
    }

    return &kUnknownPragmaDirective;
}

// Handle a `#pragma` directive
static void HandlePragmaDirective(PreprocessorDirectiveContext* context)
{
    // Try to read the sub-directive name.
    Token subDirectiveToken = PeekRawToken(context);

    // The sub-directive had better be an identifier
    if (subDirectiveToken.getTypeTag() != TokenType::Identifier)
    {
        GetSink(context)->diagnose(
            Diagnostics::ExpectedPragmaDirectiveName{.location = GetDirectiveLoc(context)});
        SkipToEndOfLine(context);
        return;
    }
    AdvanceRawToken(context);

    // Look up the handler for the sub-directive.
    PragmaDirective const* subDirective = findPragmaDirective(subDirectiveToken.getName()->text);

    // Apply the sub-directive-specific callback
    (subDirective->callback)(context, subDirectiveToken);
}

static void HandleExtensionDirective(PreprocessorDirectiveContext* context)
{
    SkipToEndOfLine(context);
}

/// Try to record a language directive in this source segment.
///
/// Preserving the first location lets the translation-unit layer combine independently
/// preprocessed source segments while still reporting both sides of a conflict.
/// `slangLanguageVersion` is meaningful only for Slang. The return value is true when the
/// directive agrees with the first selection and the caller may commit its version-specific state;
/// false means a diagnostic was emitted and the first selection must remain in force.
///
/// Consider a source segment containing `#version 450` followed by `#language slang 2026`. The
/// first directive records GLSL. The second emits `ConflictingSourceLanguageDirectives`, returns
/// false, and leaves GLSL as the segment's selection so preprocessing cannot change grammars
/// partway through one source file.
///
/// `_applySourceLanguageDirective` diagnoses the same conflict across primary files, while
/// `Linkage::findAndIncludeFile` handles directives discovered by a semantic `__include`.
static bool _tryApplySourceLanguageDirective(
    PreprocessorDirectiveContext* context,
    SourceLanguage language,
    SlangLanguageVersion slangLanguageVersion = SLANG_LANGUAGE_VERSION_UNKNOWN)
{
    auto& directive = context->m_preprocessor->sourceLanguageDirective;
    if (directive.language == SourceLanguage::Unknown)
    {
        directive.language = language;
        directive.location = GetDirectiveLoc(context);
        directive.slangLanguageVersion = slangLanguageVersion;
        return true;
    }
    if (directive.language != language)
    {
        // A translation unit needs one effective source language before parsing starts. Preserve
        // the first content-level selection so a later conflicting directive cannot silently
        // change how only part of the input is parsed.
        GetSink(context)->diagnose(Diagnostics::ConflictingSourceLanguageDirectives{
            .location = GetDirectiveLoc(context),
            .firstLocation = directive.location});
        return false;
    }

    if (language != SourceLanguage::Slang)
        return true;

    // Every accepted Slang directive is created by `HandleLanguageDirective` after it has parsed a
    // valid version. Make that producer contract explicit before comparing the first and current
    // directives; GLSL reaches the early return above and intentionally carries no Slang version.
    SLANG_RELEASE_ASSERT(slangLanguageVersion != SLANG_LANGUAGE_VERSION_UNKNOWN);
    SLANG_RELEASE_ASSERT(directive.slangLanguageVersion != SLANG_LANGUAGE_VERSION_UNKNOWN);
    if (directive.slangLanguageVersion != slangLanguageVersion)
    {
        GetSink(context)->diagnose(Diagnostics::ConflictingSlangLanguageVersionDirectives{
            .location = GetDirectiveLoc(context),
            .firstLocation = directive.location});
        return false;
    }
    return true;
}

static void HandleVersionDirective(PreprocessorDirectiveContext* context)
{
    int version = SLANG_LANGUAGE_VERSION_UNKNOWN;
    switch (PeekTokenType(context))
    {
    case TokenType::IntegerLiteral:
        version = stringToInt(AdvanceToken(context).getLogicalSpelling());
        break;
    default:
        GetSink(context)->diagnose(
            Diagnostics::ExpectedIntegralVersionNumber{.location = GetDirectiveLoc(context)});
        break;
    }

    SkipToEndOfLine(context);

    if (isValidGLSLVersion(version))
    {
        _tryApplySourceLanguageDirective(context, SourceLanguage::GLSL);
    }
    else
    {
        GetSink(context)->diagnose(Diagnostics::UnknownLanguageVersion{
            .version = String(version),
            .location = GetDirectiveLoc(context)});
    }
}

// Handle language directive. The syntax is:
//
//     "#lang" ["slang"] <version>
//
// or
//
//     "#language" ["slang"] <version>
static void HandleLanguageDirective(PreprocessorDirectiveContext* context)
{
    bool languageSpecified = false;
    bool hasVersionToken = false;
    Token versionToken{};

    if (PeekTokenType(context) == TokenType::Identifier)
    {
        // start by parsing the language (optional)
        auto token = AdvanceToken(context);
        if (token.getLogicalSpelling().caseInsensitiveEquals(toSlice("slang")))
        {
            token = AdvanceToken(context);
            languageSpecified = true;
        }

        // set language version token
        versionToken = token;
        hasVersionToken = true;
    }
    else if (PeekTokenType(context) == TokenType::IntegerLiteral)
    {
        versionToken = AdvanceToken(context);
        hasVersionToken = true;
    }
    else
    {
        GetSink(context)->diagnose(
            Diagnostics::ExpectedIntegralVersionNumber{.location = GetDirectiveLoc(context)});
    }

    SkipToEndOfLine(context);

    if (hasVersionToken)
    {
        // Note: Returns SLANG_LANGUAGE_VERSION_UNKNOWN if the language version
        // is not found.
        int version = TypeTextUtil::findLanguageVersion(versionToken.getLogicalSpelling());

        if (isValidSlangLanguageVersion(version))
        {
            auto slangLanguageVersion = static_cast<SlangLanguageVersion>(version);
            if (_tryApplySourceLanguageDirective(
                    context,
                    SourceLanguage::Slang,
                    slangLanguageVersion))
            {
                context->m_preprocessor->languageVersion = slangLanguageVersion;
            }
        }
        else
        {
            // Invalid/bad version, figure out the correct diagnostics

            if ((!languageSpecified) && (versionToken.getTypeTag() == TokenType::Identifier))
            {
                // Language not specified, so we interpret the bad identifier token as a language
                GetSink(context)->diagnose(Diagnostics::UnknownLanguage{
                    .language = versionToken.getLogicalSpelling(),
                    .location = GetDirectiveLoc(context)});
            }
            else if (
                (versionToken.getTypeTag() == TokenType::IntegerLiteral) ||
                (versionToken.getTypeTag() == TokenType::Identifier))
            {
                // Either:
                // - integer literal (always interpreted as a version)
                // - identifier token AND language was specified (interpret as a version)
                GetSink(context)->diagnose(Diagnostics::UnknownLanguageVersion{
                    .version = versionToken.getLogicalSpelling(),
                    .location = GetDirectiveLoc(context)});
            }
            else
            {
                // Something other than identifier or an integer literal, assume
                // this is bad version
                GetSink(context)->diagnose(Diagnostics::ExpectedIntegralVersionNumber{
                    .location = GetDirectiveLoc(context)});
            }
        }
    }
}

// Handle an invalid directive
static void HandleInvalidDirective(PreprocessorDirectiveContext* context)
{
    GetSink(context)->diagnose(Diagnostics::UnknownPreprocessorDirective{
        .directive = GetDirectiveName(context),
        .location = GetDirectiveLoc(context)});
    SkipToEndOfLine(context);
}

// Callback interface used by preprocessor directives
typedef void (*PreprocessorDirectiveCallback)(PreprocessorDirectiveContext* context);

enum PreprocessorDirectiveFlag : unsigned int
{
    // Should this directive be handled even when skipping disbaled code?
    ProcessWhenSkipping = 1 << 0,

    /// Allow the handler for this directive to advance past the
    /// directive token itself, so that it can control lexer behavior
    /// more closely.
    DontConsumeDirectiveAutomatically = 1 << 1,
};

// Information about a specific directive
struct PreprocessorDirective
{
    // name of the directive
    char const* name;

    // Callback to handle the directive
    PreprocessorDirectiveCallback callback;

    unsigned int flags;
};

// A simple array of all the directives we know how to handle.
// TODO(tfoley): considering making this into a real hash map,
// and then make it easy-ish for users of the codebase to add
// their own directives as desired.
static const PreprocessorDirective kDirectives[] = {
    {"if", &HandleIfDirective, ProcessWhenSkipping},
    {"ifdef", &HandleIfDefDirective, ProcessWhenSkipping},
    {"ifndef", &HandleIfNDefDirective, ProcessWhenSkipping},
    {"else", &HandleElseDirective, ProcessWhenSkipping},
    {"elif", &HandleElifDirective, ProcessWhenSkipping},
    {"endif", &HandleEndIfDirective, ProcessWhenSkipping},

    {"include", &HandleIncludeDirective, DontConsumeDirectiveAutomatically},
    {"define", &HandleDefineDirective, 0},
    {"undef", &HandleUndefDirective, 0},
    {"warning", &HandleWarningDirective, DontConsumeDirectiveAutomatically},
    {"error", &HandleErrorDirective, DontConsumeDirectiveAutomatically},
    {"line", &HandleLineDirective, 0},
    {"pragma", &HandlePragmaDirective, 0},

    {"language", &HandleLanguageDirective, 0},
    {"lang", &HandleLanguageDirective, 0},

    // GLSL
    {"version", &HandleVersionDirective, 0},
    {"extension", &HandleExtensionDirective, 0},


    {nullptr, nullptr, 0},
};

static const PreprocessorDirective kInvalidDirective = {
    nullptr,
    &HandleInvalidDirective,
    0,
};

// Look up the directive with the given name.
static PreprocessorDirective const* FindDirective(String const& name)
{
    char const* nameStr = name.getBuffer();
    for (int ii = 0; kDirectives[ii].name; ++ii)
    {
        if (strcmp(kDirectives[ii].name, nameStr) != 0)
            continue;

        return &kDirectives[ii];
    }

    return &kInvalidDirective;
}

// Process a directive, where the preprocessor has already consumed the
// `#` token that started the directive line.
static void HandleDirective(PreprocessorDirectiveContext* context)
{
    // Try to read the directive name.
    context->m_directiveToken = PeekRawToken(context);

    TokenType directiveTokenType = GetDirective(context).getTypeTag();

    // An empty directive is allowed, and ignored.
    switch (directiveTokenType)
    {
    case TokenType::EndOfFile:
    case TokenType::EndOfDirective:
        return;

    default:
        break;
    }

    // Otherwise the directive name had better be an identifier
    if (directiveTokenType != TokenType::Identifier)
    {
        GetSink(context)->diagnose(
            Diagnostics::ExpectedPreprocessorDirectiveName{.location = GetDirectiveLoc(context)});
        SkipToEndOfLine(context);
        return;
    }

    // Look up the handler for the directive.
    PreprocessorDirective const* directive = FindDirective(GetDirectiveName(context));

    // If we are skipping disabled code, and the directive is not one
    // of the small number that need to run even in that case, skip it.
    if (isSkipping(context) && !(directive->flags & PreprocessorDirectiveFlag::ProcessWhenSkipping))
    {
        SkipToEndOfLine(context);
        return;
    }

    if (!(directive->flags & PreprocessorDirectiveFlag::DontConsumeDirectiveAutomatically))
    {
        // Consume the directive name token.
        AdvanceRawToken(context);
    }

    // Apply the directive-specific callback
    (directive->callback)(context);

    // We expect the directive callback to consume the entire line, so if
    // it hasn't that is a parse error.
    expectEndOfDirective(context);
}

void Preprocessor::popInputFile()
{
    auto inputFile = m_currentInputFile;
    SLANG_ASSERT(inputFile);

    // We expect the file to be at its end, so that the
    // next token read would be an end-of-file token.
    //
    auto expansionStream = inputFile->getExpansionStream();
    Token eofToken = expansionStream->peekRawToken();
    SLANG_ASSERT(eofToken.getTypeTag() == TokenType::EndOfFile);

    // If there are any open preprocessor conditionals in the file, then
    // we need to diagnose them as an error, because they were not closed
    // at the end of the file.
    //
    for (auto conditional = inputFile->getInnerMostConditional(); conditional;
         conditional = conditional->parent)
    {
        GetSink(this)->diagnose(Diagnostics::EndOfFileInPreprocessorConditional{
            .directive = conditional->ifToken.getLogicalSpelling(),
            .location = eofToken.getLoc(),
            .directiveLoc = conditional->ifToken.getLoc()});
    }

    {
        SourceView* sourceView = inputFile->getLexer()->m_sourceView;
        auto lastSegment = sourceView->getLastSegment();
        absoluteSourceLocCounter +=
            SourceRange(lastSegment.begin, sourceView->getRange().end).getSize();
        includedFiles.remove(sourceView->getSourceFile()->getPathInfo().getMostUniqueIdentity());
    }

    // We will update the current file to the parent of whatever
    // the `inputFile` was (usually the file that `#include`d it).
    //
    auto parentFile = inputFile->m_parent;
    m_currentInputFile = parentFile;

    // As a subtle special case, if this is the *last* file to be popped,
    // then we will update the canonical EOF token used by the preprocessor
    // to be the EOF token for `inputFile`, so that the source location
    // information returned will be accurate.
    //
    if (!parentFile)
    {
        endOfFileToken = eofToken;
    }
    else
    {
        // We resume the parent's location map at its next unexpanded token.
        // If the header defined a macro used at that position, expanding it
        // could return the definition's location in the header instead.
        // The new segment must begin in the parent's physical `SourceView`.
        SourceView* sourceView = parentFile->getLexer()->m_sourceView;
        sourceView->addAbsoluteSegment(
            parentFile->getExpansionStream()->peekRawToken().getLoc(),
            absoluteSourceLocCounter);
    }

    delete inputFile;
}

// Read one token using the full preprocessor, with all its behaviors.
static Token ReadToken(Preprocessor* preprocessor)
{
    for (;;)
    {
        auto inputFile = preprocessor->m_currentInputFile;
        if (!inputFile)
            return preprocessor->endOfFileToken;

        auto expansionStream = inputFile->getExpansionStream();

        // Look at the next raw token in the input.
        Token token = expansionStream->peekRawToken();
        if (token.getTypeTag() == TokenType::EndOfFile)
        {
            preprocessor->popInputFile();
            continue;
        }

        // If we have a directive (`#` at start of line) then handle it
        if ((token.getTypeTag() == TokenType::Pound) &&
            (token.getFlags() & TokenFlag::AtStartOfLine))
        {
            // Skip the `#`
            expansionStream->readRawToken();

            // Create a context for parsing the directive
            PreprocessorDirectiveContext directiveContext;
            directiveContext.m_preprocessor = preprocessor;
            directiveContext.m_parseError = false;
            directiveContext.m_haveDoneEndOfDirectiveChecks = false;
            directiveContext.m_inputFile = inputFile;

            // Parse and handle the directive
            HandleDirective(&directiveContext);
            continue;
        }

        // otherwise, if we are currently in a skipping mode, then skip tokens
        if (inputFile->isSkipping())
        {
            expansionStream->readRawToken();
            continue;
        }

        token = expansionStream->peekToken();
        if (token.getTypeTag() == TokenType::EndOfFile)
        {
            preprocessor->popInputFile();
            continue;
        }

        expansionStream->readToken();
        return token;
    }
}

// clean up after an environment
Environment::~Environment()
{
    for (const auto& [_, macro] : this->macros)
        delete macro;
}

// Add a simple macro definition from a string (e.g., for a
// `-D` option passed on the command line
static void DefineMacro(Preprocessor* preprocessor, String const& key, String const& value)
{
    PathInfo pathInfo = PathInfo::makeCommandLine();

    MacroDefinition* macro = new MacroDefinition(preprocessor->getTokenPool());
    macro->flavor = MacroDefinition::Flavor::ObjectLike;

    auto sourceManager = preprocessor->getSourceManager();

    SourceFile* keyFile = sourceManager->createSourceFileWithString(pathInfo, key);
    SourceFile* valueFile = sourceManager->createSourceFileWithString(pathInfo, value);

    // Note that we don't need to pass a special source loc to identify that these are defined on
    // the command line because the PathInfo on the SourceFile, is marked 'command line'.
    SourceView* keyView = sourceManager->createSourceView(keyFile, nullptr, SourceLoc::fromRaw(0));
    SourceView* valueView =
        sourceManager->createSourceView(valueFile, nullptr, SourceLoc::fromRaw(0));

    // Use existing `Lexer` to generate a token stream.
    Lexer lexer;
    lexer.initialize(
        valueView,
        GetSink(preprocessor),
        preprocessor->getNamePool(),
        preprocessor->getTokenPool());
    macro->tokens = lexer.readAllTokens();

    Dictionary<Name*, Index> mapParamNameToIndex;
    _parseMacroOps(preprocessor, macro, mapParamNameToIndex);

    Name* keyName = preprocessor->getNamePool()->getName(key);

    macro->nameAndLoc.name = keyName;
    macro->nameAndLoc.loc = keyView->getRange().begin;

    MacroDefinition* oldMacro = NULL;
    if (preprocessor->globalEnv.macros.tryGetValue(keyName, oldMacro))
    {
        delete oldMacro;
    }

    preprocessor->globalEnv.macros[keyName] = macro;
    reportMacroDefinitionForContentAssist(preprocessor, macro);
}

// read the entire input into tokens
static TokenList ReadAllTokens(Preprocessor* preprocessor)
{
    TokenList tokens(preprocessor->getTokenPool());
    for (;;)
    {
        Token token = ReadToken(preprocessor);

        switch (token.getTypeTag())
        {
        default:
            tokens.add(token);
            break;

        case TokenType::EndOfFile:
            // Note: we include the EOF token in the list,
            // since that is expected by the `TokenList` type.
            tokens.add(token);
            return tokens;

        case TokenType::EndOfDirective:
        case TokenType::Invalid:
            break;
        }
    }
}

static void finalCheckPragmaWarnings(Preprocessor* preprocessor)
{
    auto tracker = preprocessor->warningStateTracker;
    if (tracker)
    {
        auto sink = GetSink(preprocessor);
        for (const auto& pushed : tracker->stack)
        {
            sink->diagnose(Diagnostics::PragmaWarningPushNotPopped{.location = pushed});
        }
        tracker->stack.clearAndDeallocate();
    }
}

} // namespace preprocessor

/// Try to look up a macro with the given `macroName` and produce its value as a string
Result findMacroValue(
    Preprocessor* preprocessor,
    char const* macroName,
    String& outValue,
    SourceLoc& outLoc)
{
    using namespace preprocessor;

    auto namePool = preprocessor->namePool;
    auto macro = LookupMacro(&preprocessor->globalEnv, namePool->getName(macroName));
    if (!macro)
        return SLANG_FAIL;
    if (macro->flavor != MacroDefinition::Flavor::ObjectLike)
        return SLANG_FAIL;

    MacroInvocation* invocation =
        new MacroInvocation(preprocessor, macro, SourceLoc(), SourceLoc());

    // Note: Since we are only expanding the one macro, we should not treat any
    // other macros as "busy" at the start of expansion.
    //
    invocation->prime(/*nextBusyMacroInvocation:*/ nullptr);

    String value;
    for (bool first = true;; first = false)
    {
        Token token = invocation->readToken();
        if (token.getTypeTag() == TokenType::EndOfFile)
            break;

        if (!first && (token.getFlags() & TokenFlag::AfterWhitespace))
            value.append(" ");
        value.append(token.getLogicalSpelling());
    }

    delete invocation;

    outValue = value;
    outLoc = macro->getLoc();
    return SLANG_OK;
}

TokenList preprocessSource(
    SourceFile* file,
    TokenPool* tokenPool,
    DiagnosticSink* sink,
    IncludeSystem* includeSystem,
    Dictionary<String, String> const& defines,
    Linkage* linkage,
    SourceLanguageDirective& outSourceLanguageDirective,
    SlangLanguageVersion& outLanguageVersion,
    PreprocessorHandler* handler)
{
    PreprocessorDesc desc;

    desc.sink = sink;
    desc.tokenPool = tokenPool;
    desc.includeSystem = includeSystem;
    desc.handler = handler;

    desc.defines = &defines;

    desc.fileSystem = linkage->getFileSystemExt();
    desc.namePool = linkage->getNamePool();
    desc.sourceManager = linkage->getSourceManager();

    if (linkage->isInLanguageServer())
    {
        desc.contentAssistInfo = &linkage->contentAssistInfo.preprocessorInfo;
    }

    // Only create a new WarningStateTracker if the sink doesn't already have one.
    // This ensures pragma warning states are preserved across included files.
    if (!desc.sink->getSourceWarningStateTracker())
    {
        preprocessor::WarningStateTracker* wst =
            new preprocessor::WarningStateTracker(desc.sourceManager);
        desc.sink->setSourceWarningStateTracker(wst);
    }

    return preprocessSource(file, desc, outSourceLanguageDirective, outLanguageVersion);
}

TokenList preprocessSource(
    SourceFile* file,
    PreprocessorDesc const& desc,
    SourceLanguageDirective& outSourceLanguageDirective,
    SlangLanguageVersion& outLanguageVersion)
{
    using namespace preprocessor;

    SLANG_RELEASE_ASSERT(desc.tokenPool);
    Preprocessor preprocessor;
    preprocessor.tokenPool = desc.tokenPool;

    preprocessor.sink = desc.sink;
    preprocessor.includeSystem = desc.includeSystem;
    preprocessor.fileSystem = desc.fileSystem;
    preprocessor.namePool = desc.namePool;

    preprocessor.endOfFileToken =
        desc.tokenPool->createEndOfFile(SourceLoc(), TokenFlag::AtStartOfLine);
    preprocessor.contentAssistInfo = desc.contentAssistInfo;

    preprocessor.warningStateTracker =
        dynamicCast<preprocessor::WarningStateTracker>(desc.sink->getSourceWarningStateTracker());

    // Continue the absolute-location axis from the previous pass that shared this tracker.
    //
    // Correctness relies on a pass-ordering invariant the timeline depends on but cannot check:
    // `preprocessSource` runs once per file, in include order, so the seeded ranges are disjoint
    // and absolute-location order matches include/program order. That is exactly what keeps
    // `WarningTimeline::addEntry`'s strictly-increasing insert guard (`location >
    // maxKnownLocation`) satisfied across files. Each file is preprocessed at most once per
    // tracker: `Linkage::findAndIncludeFile` de-dupes via the module's included-source-file map. If
    // a pass ever ran out of include order, or a file were re-preprocessed against the same
    // tracker, the seeded range could overlap a prior file's range and `#pragma warning` state
    // would be mis-resolved *silently* (entries dropped on the `PragmaWarningCannotInsertHere`
    // path, or a wrong suppression).
    if (preprocessor.warningStateTracker)
    {
        preprocessor.absoluteSourceLocCounter =
            preprocessor.warningStateTracker->persistedAbsoluteSourceLocCounter;
    }

    // Add builtin macros
    {
        auto namePool = desc.namePool;

        const char* const builtinNames[] = {"__FILE__", "__LINE__"};
        const MacroDefinition::Opcode builtinOpcodes[] = {
            MacroDefinition::Opcode::BuiltinFile,
            MacroDefinition::Opcode::BuiltinLine};

        for (Index i = 0; i < SLANG_COUNT_OF(builtinNames); i++)
        {
            auto name = namePool->getName(builtinNames[i]);

            MacroDefinition::Op op;
            op.opcode = builtinOpcodes[i];

            MacroDefinition* macro = new MacroDefinition(desc.tokenPool);
            macro->flavor = MacroDefinition::Flavor::BuiltinObjectLike;
            macro->nameAndLoc = NameLoc(name);
            macro->ops.add(op);

            preprocessor.globalEnv.macros[name] = macro;
        }
    }

    auto sourceManager = desc.sourceManager;
    preprocessor.sourceManager = sourceManager;

    auto handler = desc.handler;
    preprocessor.handler = handler;

    if (desc.defines)
    {
        for (const auto& [key, value] : *desc.defines)
            DefineMacro(&preprocessor, key, value);
    }

    {
        // This is the originating source we are compiling - there is no 'initiating' source loc,
        // so pass SourceLoc(0) - meaning it has no initiating location.
        SourceView* sourceView =
            sourceManager->createSourceView(file, nullptr, SourceLoc::fromRaw(0));

        // create an initial input stream based on the provided buffer
        InputFile* primaryInputFile = new InputFile(&preprocessor, sourceView);
        preprocessor.pushInputFile(
            primaryInputFile,
            sourceView->getRange().begin,
            file->getPathInfo().getMostUniqueIdentity());
    }

    TokenList tokens = ReadAllTokens(&preprocessor);

    if (handler)
    {
        handler->handleEndOfTranslationUnit(&preprocessor);
    }

    finalCheckPragmaWarnings(&preprocessor);

    // Hand the advanced counter back so the next `__include` pass continues the axis. The counter
    // only ever advances within a pass (pushInputFile/popInputFile add non-negative offsets), so
    // the value handed back must not be below the value seeded above.
    //
    // Use a release assert (not `SLANG_ASSERT`, which is elided / becomes `SLANG_ASSUME` in release
    // builds): violating monotonicity silently corrupts pragma-warning state in shipping
    // slangc/slangd. This also guards against `SourceLoc::RawValue` (a `uint32_t`) wrapping once
    // the counter accumulates across every `__include`d file of a very large translation unit -- on
    // wrap the new value would be smaller than the persisted one, so the assert fires loudly
    // instead of re-introducing the cross-file location aliasing this fix removes.
    if (preprocessor.warningStateTracker)
    {
        SLANG_RELEASE_ASSERT(
            preprocessor.absoluteSourceLocCounter >=
            preprocessor.warningStateTracker->persistedAbsoluteSourceLocCounter);
        preprocessor.warningStateTracker->persistedAbsoluteSourceLocCounter =
            preprocessor.absoluteSourceLocCounter;
    }

    // debugging: build the pre-processed source back together
#if 0
    StringBuilder sb;
    for (auto t : tokens)
    {
        if (t.getFlags() & TokenFlag::AtStartOfLine)
        {
            sb << "\n";
        }
        else if (t.getFlags() & TokenFlag::AfterWhitespace)
        {
            sb << " ";
        }

        sb << t.Content;
    }

    String s = sb.produceString();
#endif

    outSourceLanguageDirective = preprocessor.sourceLanguageDirective;
    if (preprocessor.languageVersion != SLANG_LANGUAGE_VERSION_UNKNOWN)
        outLanguageVersion = preprocessor.languageVersion;
    return tokens;
}

} // namespace Slang
