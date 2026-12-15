---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:01:19Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: aa2fe31dd5ee03bce67e82b1599908a0c38b27ce1e66b0c988d3c3fbd0f211a9
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Token Reference

This document catalogs the lexeme kinds that the Slang lexer emits, and
the data structures that carry them. The intended reader is a developer
extending the lexer or writing tooling that consumes Slang source.

## Source

The catalog is reverse-engineered from:

- [lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua) —
  the single schema of every lexeme class: its parent, whether it is
  abstract, and the description that diagnostics print. It replaces the
  old X-macro header `slang-token-defs.h`, which no longer exists.
- [slang-lexeme-defs.h](../../../../source/compiler-core/slang-lexeme-defs.h)
  — a FIDDLE template that expands the schema into the `LexemeTypeTag`
  enum, the `LexemeTypes::*` class ranges, and
  `getLexemeTypeTagDescription`. `TokenType` aliases `LexemeTypeTag`.
- [slang-token-types.h](../../../../source/compiler-core/slang-token-types.h)
  and
  [slang-raw-lexeme-types.h](../../../../source/compiler-core/slang-raw-lexeme-types.h)
  — FIDDLE templates for typed wrappers (`IdentifierToken`,
  `RawIdentifier`, `NewLineTrivia`, ...).
- [slang-token.h](../../../../source/compiler-core/slang-token.h) /
  [slang-token.cpp](../../../../source/compiler-core/slang-token.cpp) —
  `Lexeme`, `Token`, `TokenFlag`, `TriviaList`, and the `TokenPool` that
  owns shared records.
- [slang-lexer.h](../../../../source/compiler-core/slang-lexer.h) /
  [slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp) —
  the `Lexer` that produces lexemes and tokens, and `TokenReader`.
- [slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)
  — the consumer that reads the token flags and the `EndOfDirective`
  marker, and the owner of angle-bracket include-path assembly in
  `HandleIncludeDirective`.

## Lexemes, tokens, and trivia

The lexer works in two layers. A `Lexeme` is one occurrence of a *raw
token* or of *trivia*. A `Token` groups one raw token with its leading
and trailing trivia. Whitespace, newlines, and comments are therefore
not separate entries in the token stream the preprocessor and parser
read; they hang off a neighboring token (`Token::getLeadingTrivia`,
`Token::getTrailingTrivia`).

- `Lexer::readLexeme` returns one raw token or one trivia lexeme,
  including EOF. `readAllLexemes` and `readAllMarkupLexemes` (raw tokens
  and comments only) collect them.
- `Lexer::readToken` returns a token with its trivia. Trailing trivia
  stops at the next raw lexeme or just after the first unescaped newline
  outside a comment; the rest leads the next token. `readAllTokens`
  collects tokens up to and including EOF.
- `Lexer::readTokenWithNewlines` is the variant the preprocessor's
  `LexerInputStream` uses. It additionally returns an `EndOfDirective`
  token for each unescaped newline outside a comment, so a directive
  body can be bounded without a trivia scan.

Every occurrence keeps its own `SourceLoc` and `TokenFlags` and borrows
its kind, spellings, and optional `Name*` from the `TokenPool`, which
must outlive the occurrences.

### Lexeme class hierarchy

The classes are declared in `defineLexemeClasses` in
[lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua).
Abstract classes group concrete kinds; the parser can test a group with
`Token::is<T>()` or `Token::as<T>()` (for example
`NumericLiteralToken`). Concrete tags are assigned in a depth-first
traversal, so a class covers a contiguous tag range and `contains` is
one range test; compiled modules store these tag values.

```text
Lexeme
  Trivia
    Comment: LineComment, BlockComment
    WhiteSpace, NewLine
  Token
    Literal
      NumericLiteral: IntegerLiteral, FloatingPointLiteral
      StringLiteral, CharLiteral
    Punctuation: (every punctuation and operator kind below)
    EndOfFile, EndOfDirective, Invalid, Identifier
```

The tag `LexemeTypeTag::Unknown` (equal to `Count`) is not a lexeme class.
It is the tag of an empty `Lexeme` or `Token`, which tests as false.

## Token-kind taxonomy

Tokens come in these groups: end markers, content tokens (literals and
identifiers), trivia, preprocessor markers, and punctuation / operators.
The description string of each concrete class (second Lua entry) is
what `TokenTypeToString` returns and diagnostics print; punctuation
kinds use their quoted spelling, such as `';'`. The "Lexer source range" column points at the lexer code that
emits the kind. In `slang-lexer.cpp` the per-character dispatch lives in
the free function `_lexTokenImpl` (line 2043). `Lexer::_readLexeme`
(line 2537) first asks `_tryLexTrivia` (line 2005) whether the cursor is
at whitespace, a newline, or a comment, and only then calls
`_lexTokenImpl`. The character-level helpers `_peek` (line 222, which
looks past a line continuation) and `_advance` (line 301, which consumes
one and records it in `Lexer::m_hasLineSplice`) sit under both.

### End markers

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `EndOfFile` | `kEOF` arm at the top of `_lexTokenImpl` (`slang-lexer.cpp` line 2051) | Description `end of file`. A non-empty token that can have leading trivia |
| `EndOfDirective` | `Lexer::_makeDirectiveEnd` (`slang-lexer.cpp` line 2654) | Description `end of line`. Not a raw spelling in the source: `readTokenWithNewlines` synthesizes it from the bytes of a newline, so the same newline also stays in the trivia of the neighboring raw token. The preprocessor tests for it in `IsEndOfLine` and drops it before returning tokens to the parser (`ReadAllTokens`) |
| `Invalid` | fall-through block at the end of `_lexTokenImpl` (`slang-lexer.cpp` lines 2498-2528) | Description `invalid character`. The lexer hit a character that matched no dispatch arm and is not a non-ASCII code point (those are folded into identifiers); it chooses between `illegalCharacterPrint`, `unexpectedEndOfInput`, and `illegalCharacterHex` by the character's value, and skips the diagnostic when `kLexerFlag_SuppressDiagnostics` is set (`Lexer::getDiagnosticSink`). The `Invalid` token is produced either way, and the preprocessor's `ReadAllTokens` then discards it |

### Content tokens

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `Identifier` | `_lexIdentifier` (line 478) and the non-ASCII branch of `_lexTokenImpl` (line 2493) | Includes every keyword; classification is deferred to the parser via syntax-decl lookup. When the lexer has a `NamePool`, the lexeme carries an interned `Name*`, retrieved with `getNameOrNull` |
| `IntegerLiteral` | `_lexNumber` (line 655) and the `0` arm of `_lexTokenImpl` (line 2103) | Decimal, `0x`/`0X` hex, `0b`/`0B` binary, or a leading-zero octal run. Any trailing suffix is part of the token's raw text; see below |
| `FloatingPointLiteral` | `_lexNumber`, `_lexNumberAfterDecimalPoint` (line 647), and the `.` arm of `_lexTokenImpl` | Accepted shapes: `1.5`, `1.` (trailing dot), `.5` (leading dot), `1e10` / `0e-3` (decimal exponent), `0x1.8p3` (hex significand with a binary `p` exponent), and the legacy `1#INF` / `0#INF` infinity form. A dot followed by `x` or `r` does *not* start a fraction — that spelling is reserved for swizzling a scalar literal, so `1.xxx` lexes as `IntegerLiteral`, `Dot`, `Identifier`. Any trailing suffix is part of the token's raw text; see below |
| `StringLiteral` | `_lexStringLiteralBody(lexer, '"')` (line 2239) / `_lexRawStringLiteralBody` (line 2233) in `slang-lexer.cpp` | Raw token text includes the opening / closing quotes; escape sequences are decoded and validated later by `getStringLiteralTokenValue` |
| `CharLiteral` | `_lexStringLiteralBody(lexer, '\'')` in `slang-lexer.cpp` (line 2244) | Single-quoted character literal. The lexer only finds the closing quote; the one-character rule is enforced at decode time by `getCharLiteralValue` (lines 1659-1723) |

Neither numeric rule validates its suffix: `_maybeLexNumberSuffix`
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
lines 560-582) folds *any* run of ASCII letters, digits, and
underscores after the numeric body into the token's raw text, and
leaves suffix acceptance and its diagnostics to the literal parser.

### Trivia (whitespace and comments)

The lexer emits these as trivia lexemes. They are attached to tokens
rather than returned as stream entries by `readToken`.
`_tryLexTrivia` is the only producer.

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `WhiteSpace` | `_lexHorizontalSpace` (line 456) via `_tryLexTrivia` | Description `whitespace`. Run of spaces / tabs |
| `NewLine` | `_handleNewLine` (line 398) via `_tryLexTrivia` | Description `end of line`. One newline; CRLF and LFCR each count as one. A backslash-newline continuation is not a `NewLine` |
| `LineComment` | `_lexLineComment` (line 404) via `_tryLexTrivia` | `// ...` up to, but not including, the end of line |
| `BlockComment` | `_lexBlockComment` (line 422) via `_tryLexTrivia` | `/* ... */`; nested block comments are not supported, and an unterminated comment ends at EOF without a diagnostic |

### Preprocessor markers

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `Pound` | `#` arm of `_lexTokenImpl` (line 2418) | Preprocessor directive prefix |
| `PoundPound` | `##` inside the `#` arm of `_lexTokenImpl` | Preprocessor token paste |
| `CompletionRequest` | `#?` inside the `#` arm of `_lexTokenImpl` (line 2428) | `#?`; emitted at the cursor position to request completion. Like `Identifier`, it receives an interned `Name*` when a `NamePool` is supplied, and the parser accepts it in several name positions |

### Punctuation and structural symbols

Listed by spelling; the lexer routes each through the per-character
`switch` in `_lexTokenImpl` in `slang-lexer.cpp`.

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `Semicolon` | `;` punctuation | |
| `Comma` | `,` punctuation | |
| `Dot` | `.` punctuation | |
| `DotDot` | `..` punctuation | Lexed as a distinct kind; no parser consumer at this commit |
| `Ellipsis` | `...` punctuation | Consumed by the preprocessor for variadic macro parameters |
| `LBrace` | `{` punctuation | |
| `RBrace` | `}` punctuation | |
| `LBracket` | `[` punctuation | |
| `RBracket` | `]` punctuation | |
| `LParent` | `(` punctuation | |
| `RParent` | `)` punctuation | |
| `Colon` | `:` punctuation | |
| `Scope` | `::` punctuation | Namespace / qualified-name separator |
| `QuestionMark` | `?` punctuation | Conditional / optional |
| `RightArrow` | `->` punctuation | Function return type, member access through pointer |
| `DoubleRightArrow` | `=>` punctuation | Lambda syntax (its only parser consumer) |
| `At` | `@` punctuation (`slang-lexer.cpp` line 2479) | Lexed as a distinct kind; no parser consumer at this commit |
| `Dollar` | `$` punctuation (`slang-lexer.cpp` lines 2480-2488) | Prefixes a Slang value operand inside a `spirv_asm` block (`$this`, `$location` in [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 1476); also introduces the compile-time `$for` statement, which `parseCompileTimeStmt` in [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) (line 7405) still reads but diagnoses as deprecated from language version 2025 and as removed from 202c |
| `DollarDollar` | `$$` punctuation (`slang-lexer.cpp` lines 2480-2488) | Prefixes a Slang *type* operand inside a `spirv_asm` block (`result:$$float2` in [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 1476) |

### Operators

Assignment, arithmetic, comparison, logical, and bitwise operators.

The lexer takes the longest spelling that matches, and implements the
rule as nested lookahead rather than a table: an arm of the outer
per-character `switch` consumes its character and then switches again
on `_peek`, returning the shorter kind only from a `default:` arm. The
`>`-prefixed family is the worked example
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
lines 2351-2370) — a second `>` is consumed, and a following `=` then
yields `OpShrAssign`, so `>>=` is a single token; without the `=` the
inner arm falls back to `OpRsh`, an `=` directly after the first `>`
gives `OpGeq`, and anything else gives `OpGreater`. The other multi-character
operators are resolved the same way. The choice is made with no parse
context; the `OpLess` and `OpRsh` rows below name the two cases the
parser has to revisit.

| TokenKind | Lexer source range | Notes |
| --- | --- | --- |
| `OpAssign` | `=` punctuation | |
| `OpAdd` | `+` punctuation | |
| `OpSub` | `-` punctuation | |
| `OpMul` | `*` punctuation | |
| `OpDiv` | `/` punctuation | |
| `OpMod` | `%` punctuation | |
| `OpNot` | `!` punctuation | Logical not |
| `OpBitNot` | `~` punctuation | Bitwise not |
| `OpLsh` | `<<` punctuation | |
| `OpRsh` | `>>` punctuation | In a generic argument list such as `Box<Box<int>>` the parser splits it: `TokenPool::splitRightShift` returns the second `>` as a new token, and `TokenReader::replaceLookaheadToken` installs it (see the `OpRshToken` branch in [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) near line 3098) |
| `OpEql` | `==` punctuation | |
| `OpNeq` | `!=` punctuation | |
| `OpGreater` | `>` punctuation | |
| `OpLess` | `<` punctuation | Disambiguated from generic application by the parser; see [../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md) |
| `OpGeq` | `>=` punctuation | |
| `OpLeq` | `<=` punctuation | |
| `OpAnd` | `&&` punctuation | Logical and |
| `OpOr` | `\|\|` punctuation | Logical or |
| `OpBitAnd` | `&` punctuation | Bitwise / address-of |
| `OpBitOr` | `\|` punctuation | |
| `OpBitXor` | `^` punctuation | |
| `OpInc` | `++` punctuation | |
| `OpDec` | `--` punctuation | |
| `OpAddAssign` | `+=` punctuation | |
| `OpSubAssign` | `-=` punctuation | |
| `OpMulAssign` | `*=` punctuation | |
| `OpDivAssign` | `/=` punctuation | |
| `OpModAssign` | `%=` punctuation | |
| `OpShlAssign` | `<<=` punctuation | |
| `OpShrAssign` | `>>=` punctuation | |
| `OpAndAssign` | `&=` punctuation | |
| `OpOrAssign` | `\|=` punctuation | |
| `OpXorAssign` | `^=` punctuation | |

## Token data layout

`Lexeme` and `Token` in
[slang-token.h](../../../../source/compiler-core/slang-token.h) are
small trivially copyable handles. A `Token` is a pointer to a shared
`TokenObj` plus the occurrence's own location and flags:

```cpp
struct Token
{
    // ...
    const TokenObj* m_object = nullptr; // shared: raw lexeme + trivia arrays
    SourceLoc m_loc;
    TokenFlags m_flags = 0;
};
```

The shared `TokenObj` points at a `LexemeObj` for the raw lexeme and at
two arrays of trivia `LexemeObj` pointers (leading and trailing). A
`LexemeObj` holds the kind tag, a physical spelling, a logical spelling,
and an optional `Name*`. `TokenPool` interns both kinds of record, so
equal occurrences share one `LexemeObj` or `TokenObj`.

- The **physical spelling** is the exact bytes the lexer consumed,
  including any escaped newlines. For a synthesized token it is the
  supplied text.
- The **logical spelling** is the same text with escaped newlines
  removed. It is what consumers use as "the token text":
  `getIntegerLiteralValue`, `getStringLiteralTokenValue`, and
  `HandleIncludeDirective` all read it. `Lexer::_getLogicalSpelling`
  builds it only when `m_hasLineSplice` was set while reading, so the
  two spellings are the same slice in the common case.
- `getNameOrNull` is non-null only for `Identifier` and
  `CompletionRequest` lexemes made by a lexer that has a `NamePool`, or
  for tokens created from a `Name`.
- `getSpellingRange` returns the location plus the physical length, so
  a token's range covers any folded continuation. Trivia locations are
  offsets from the raw token's location.

`TokenReader` in
[slang-lexer.h](../../../../source/compiler-core/slang-lexer.h) gives
lookahead over an array of tokens and repeats EOF at the end. For a
subrange, such as one macro argument, the EOF copies the spelling,
location, and flags of the entry at the end of the range
(`TokenPool::createEndOfFileAt`).

## Token flags

`TokenFlag` (declared in
[slang-token.h](../../../../source/compiler-core/slang-token.h)) is a
bitmask that records the logical whitespace context of one occurrence.
It has two bits:

| Flag | Meaning |
| --- | --- |
| `AtStartOfLine` | The occurrence is the first thing on a logical line — set after a `NewLine` and preserved across intervening whitespace and comments, so escaped newlines (which are not `NewLine` lexemes) do not start a new one (used by the preprocessor for directive recognition) |
| `AfterWhitespace` | The occurrence was preceded by whitespace or a comment; the preprocessor reads it to preserve spacing when stringizing and to tell a function-like macro definition (`NAME(` with no gap) from an object-like one |

`Lexer::_readLexeme` maintains the flags in `m_tokenFlags`. After a
`NewLine` it sets both bits; after `WhiteSpace`, `LineComment`, or
`BlockComment` it adds `AfterWhitespace`; after any other kind it clears
both. The initial value, set in `Lexer::initialize`, has both bits set
because the start of a file counts as the start of a line. Each lexeme
is stamped with the value held *before* it was read.

The flags describe logical whitespace, which preprocessing can change
independently of the physical trivia: macro expansion ORs `AtStartOfLine`
into the first expanded token with `Token::withFlags` when the
invocation started a line (`slang-preprocessor.cpp` lines 1975-1981).

Because escaped newlines do not clear `AtStartOfLine`, a preprocessor
directive body may be continued onto the next physical line. A directive body runs to the next `EndOfDirective` token
(`IsEndOfLine` in
[slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)
lines 2645-2657), and a folded continuation emits none, so this is one
macro whose body is `((x) + 1)`:

```slang
#define BUMP(x) \
    ((x) + 1)
```

Directive *recognition* is the reader of the flag itself: a `Pound`
token starts a directive only when it carries `AtStartOfLine`
([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)
lines 4833-4834).

## Special-case lexing rules

The lexer implements these context-sensitive rules:

- **Backslash line continuation.** A `\` immediately before a newline
  is folded out by `_peek` (lookahead) and `_advance` (consumption), and
  `_advance` sets `m_hasLineSplice`. The physical spelling keeps the
  continuation; `Lexer::_getLogicalSpelling` (using `_getLineSpliceEnd`)
  strips it from the logical spelling.

  Folding sits *below* comment recognition: `_lexLineComment`
  (`slang-lexer.cpp` lines 404-420) ends the comment when `_peek`
  reports a newline, and `_peek` (lines 222-299) has already looked
  past any continuation. A `//` comment whose line ends in `\`
  therefore swallows the next physical line as well:

  ```slang
  // this comment continues with a backslash \
  int swallowed = 0;
  ```
- **`<...>` after `#include`.** The lexer has no include-header mode:
  it emits ordinary `OpLess`, path, and `OpGreater` tokens.
  `HandleIncludeDirective` in
  [slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)
  reassembles the path by concatenating the logical spellings of the
  tokens between `<` and `>`; the quoted form is a single
  `StringLiteral`.
- **Raw string literals.** A string opened with `R"delimiter(` is
  closed only by `)delimiter"` for an arbitrary `delimiter`. Inside,
  no escape decoding is performed and newlines are kept, but the shared
  character reader still folds a backslash immediately followed by a
  newline, so that one sequence stays in the physical spelling and is
  absent from the logical spelling that `getRawStringLiteralTokenValue`
  reads. Implementation lives in `_lexRawStringLiteralBody`
  (`slang-lexer.cpp` lines 1791-1849, with the closing-delimiter
  termination check at lines 1811-1823), invoked from the `R"` arm of
  `_lexTokenImpl` (line 2233). A bare `"` as the delimiter is rejected
  with `LexerDiagnostics::quoteCannotBeDelimiter`. An embedded NUL byte
  inside a raw or ordinary literal is diagnosed as
  `LexerDiagnostics::illegalCharacterHex` and scanning continues.
- **Character literals.** A `'`-quoted body is lexed by the same
  `_lexStringLiteralBody` helper as strings; the helper takes the
  closing quote character as its second argument (`'\''` for character
  literals at line 2244, `'"'` for strings at line 2239) rather than a
  separate single-character flag. While lexing, the helper does only the
  minimum escape handling needed to find the real closing quote — it
  steps over `\'`, `\"`, and `\\` so an escaped quote does not end the
  token — and reports only the two failures that prevent finding an end
  at all: `LexerDiagnostics::endOfFileInLiteral` and
  `LexerDiagnostics::newlineInLiteral`.

  Everything about the literal's *value* is deferred. The
  one-character rule is enforced by `getCharLiteralValue`
  (`slang-lexer.cpp` lines 1659-1723), which emits
  `LexerDiagnostics::illegalCharacterLiteral` both for a body too short
  to hold a character (`''`) and for a multi-character body, returning
  `-1`. Escape sequences, including the `\u` / `\U` Unicode forms, are
  decoded by the shared `_decodeStringEscape`, and a malformed UTF-8
  body reports `invalidUtf8ByteSequence`. A `CharLiteral` token is still
  produced in all of these cases; the failure surfaces only when a
  consumer asks for the value.
- **Numeric literal suffixes.** Suffix characters (`u`, `l`, `f`,
  `h`, ...) stay in the literal token's spelling; decoding is the
  consumer's job.
- **Leading-zero floating-point continuations.** A bare `0` followed
  by a base-10 exponent (`0e10`, `0E5`, `0e+1`, `0e-3`) or by the
  legacy MSVC infinity form (`0#INF`) is lexed as a
  `FloatingPointLiteral`, matching the `1e10` / `1#INF` forms. The
  `default:` arm of the `0` branch in `_lexTokenImpl`
  ([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
  line 2103) consults `_maybeLexNumberExponent` (line 607) before
  falling back to an `IntegerLiteral`; without it the exponent would be
  swallowed as an integer suffix. The sibling arms handle `0x`/`0X`
  hex, `0b`/`0B` binary, and a leading digit run that is lexed base-8
  after `LexerDiagnostics::octalLiteral`. That diagnostic is a *warning*
  (W10002, declared in
  [slang-lexer-diagnostic-defs.h](../../../../source/compiler-core/slang-lexer-diagnostic-defs.h)
  line 27), so the literal is still lexed and decoded base-8.

  `#INF` is matched by `_maybeLexNumberExponent` ahead of any base
  check, and `getFloatingPointLiteralValue` sets the value to
  `std::numeric_limits<double>::infinity()` as soon as the text
  remaining after the digits starts with `#INF` (`slang-lexer.cpp`
  lines 1261-1266). The digits before the `#` are discarded, so
  `0#INF` and `1#INF` both decode to positive infinity.
- **Identifier / keyword classification.** Every keyword arrives at
  the parser as `TokenType::Identifier`. Keyword status is determined
  by lookup in the parser's syntax-decl table; see
  [keywords-and-builtins.md](keywords-and-builtins.md).

## Source location

Every token's `SourceLoc` is a 32-bit integer decoded by
`SourceManager`
([slang-source-loc.h](../../../../source/compiler-core/slang-source-loc.h),
[slang-source-loc.cpp](../../../../source/compiler-core/slang-source-loc.cpp)).
`Token::getLoc` is the location of the raw token, not of its leading
trivia. The integer is a key into one `SourceView`, not a pair of
locations: the interpretation is chosen by the `SourceLocType` argument
(`Nominal`, which honours `#line` directives and source maps;
`Actual`, which ignores them; and `Emit`, which honours `#line` and
follows source maps except obfuscated ones). `__LINE__` reads the decoded `Nominal` location through
`SourceManager::getHumaneLoc`, so a `#line` directive is the
user-visible way to change what a token reports.

## What this catalog does not cover

- Keywords. Every keyword arrives as `TokenType::Identifier`; the
  classification and inventory live in
  [keywords-and-builtins.md](keywords-and-builtins.md).
- Grammar productions. See [grammar.md](grammar.md).
