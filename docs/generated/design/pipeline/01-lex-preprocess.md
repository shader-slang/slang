---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:10:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 4cecb1d15c31ca6e26679872b2250377ac2e2ae3d726478d3169f4d542cb55b9
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Lex and Preprocess

This document covers the first compilation stage: turning a source
buffer into a flat array of `Token` that the parser can consume. The
intended reader is a developer modifying token classification, source-
location encoding, literal-value extraction, or preprocessor directives.

## Inputs and outputs

- **Input**: a source buffer (typically loaded from disk by the
  include system) plus the active `Linkage` configuration (predefined
  macros, include paths) and a `TokenPool`, which owns the storage
  for the produced tokens (see "Token data model"). The raw file bytes are turned into source
  text by `SourceFile::decodeContentBlob`
  ([slang-source-loc.h](../../../../source/compiler-core/slang-source-loc.h),
  [slang-source-loc.cpp](../../../../source/compiler-core/slang-source-loc.cpp)),
  which strips a leading Unicode byte-order mark and decodes non-UTF-8
  encodings into a fresh blob; a BOM-free UTF-8 file is handed through
  unchanged. `SourceFile::setContents` routes through the same helper,
  so the lexer always sees BOM-free UTF-8.
- **Output**: a fully expanded `TokenList` (see
  [slang-lexer.h](../../../../source/compiler-core/slang-lexer.h)),
  meaning a sequence of `Token` values with all `#include`, macro
  expansion, and conditional preprocessor directives already resolved.
  The list ends with an `EndOfFile` token. The tokens borrow their
  spellings from the `TokenPool`, which must outlive them.

The preprocessor does **not** stream tokens to the parser. Phase 1
runs to completion and produces a flat token list, after which parsing
begins, which allows the parser arbitrary lookahead.

## Lexer

The lexer is implemented under
[source/compiler-core/](../../../../source/compiler-core):

- [slang-lexer.h](../../../../source/compiler-core/slang-lexer.h) /
  [slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp) —
  the `Lexer` struct, its `initialize` / lex driver, and the
  `TokenList`, `TokenSpan`, and `TokenReader` types.
- [slang-token.h](../../../../source/compiler-core/slang-token.h) /
  [slang-token.cpp](../../../../source/compiler-core/slang-token.cpp) —
  the `Lexeme`, `Token`, `TokenPool`, and `TriviaList` data types and
  the `TokenFlag` bits.
- [lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua)
  — the schema that declares every lexeme class (`Identifier`,
  `IntegerLiteral`, `OpAdd`, `WhiteSpace`, ...) and its parent group
  (`Literal`, `NumericLiteral`, `Punctuation`, `Trivia`, ...). Its
  header template
  [slang-lexeme-defs.h](../../../../source/compiler-core/slang-lexeme-defs.h)
  generates the `LexemeTypeTag` enum (one tag per concrete class), the
  `LexemeTypes::*` ranges, and the diagnostic description of each tag;
  [slang-token-types.h](../../../../source/compiler-core/slang-token-types.h)
  generates the typed wrappers (`IdentifierToken`, `OpRshToken`, ...)
  of the `Token` family. The generated outputs are produced by FIDDLE
  at build time. The older `slang-token-defs.h` X-macro header no
  longer exists.

### Token data model

The data model splits a lexical occurrence into a shared record and a
small per-occurrence handle, so that equal spellings share storage:

- `LexemeObj` is the pooled record: a `LexemeTypeTag` (alias
  `TokenType`, one byte), a *physical spelling*, a *logical spelling*,
  and an optional `Name*`. The physical spelling is the bytes the
  lexer consumed, including any backslash-newline continuations. The
  logical spelling is the same text with those continuations removed.
  `TokenPool::createLexeme` interns records by kind, both spellings,
  and name pointer.
- `Lexeme` is one occurrence of a record: a pointer to the
  `LexemeObj`, a `SourceLoc` (a single 32-bit integer; decoded by
  [slang-source-loc.h](../../../../source/compiler-core/slang-source-loc.h)),
  and a `TokenFlags` byte. `TokenFlag` now has two bits,
  `AtStartOfLine` and `AfterWhitespace`; the former `ScrubbingNeeded`
  and `Name` flags are gone, because the logical spelling is stored
  explicitly and the name is stored in the record.
- `Token` is a raw (non-trivia) lexeme grouped with its ordered
  leading and trailing trivia, held in a pooled `TokenObj`. `Token`
  exposes `getTypeTag`, `getLoc`, `getFlags`, `getPhysicalSpelling`,
  `getLogicalSpelling`, `getNameOrNull`, `getLeadingTrivia`, and
  `getTrailingTrivia`. Trivia are whitespace, newlines, and comments;
  `TriviaList` iterates them and derives each one's location from the
  raw token's location.
- The generated typed wrappers (`Token`'s subclasses from
  [slang-token-types.h](../../../../source/compiler-core/slang-token-types.h))
  let callers test and narrow a token with `token.is<T>()` and
  `token.as<T>()`. Each class in `lexeme-defs.lua` owns a contiguous
  range of tags, so a group such as `NumericLiteral` is recognized
  with one range test (`LexemeType::contains`). A default-constructed
  `Lexeme` or `Token` is empty and tests as false; an end-of-file
  occurrence is non-empty.
- `TokenPool` owns the records, the spelling bytes, and the retained
  `Name`s. It must outlive every occurrence that uses it. It also
  builds synthesized tokens (`createToken`, `createEndOfFile`,
  `createEndOfFileAt`) and splits a `>>` token into the unconsumed
  second `>` (`splitRightShift`), which the parser uses to close nested
  generic argument lists.

The concrete tag values are stored in compiled modules, and
`lexeme-defs.lua` notes that changing them requires a new module
format version. The token-kind catalog is in
[../syntax-reference/tokens.md](../syntax-reference/tokens.md).

### Source-location encoding

Source locations are kept as a single `uint32_t` that the
`SourceManager`
([slang-source-loc.h](../../../../source/compiler-core/slang-source-loc.h),
[slang-source-loc.cpp](../../../../source/compiler-core/slang-source-loc.cpp))
decodes back into file / line / column on demand. The encoding is
chosen so that every token carries one cheap field rather than three.

### Lexer flags and special-case rules

`LexerFlags` (declared in
[slang-lexer.h](../../../../source/compiler-core/slang-lexer.h))
currently includes `kLexerFlag_SuppressDiagnostics`, used to lex
without complaining about invalid or unsupported characters (for
example, when tokenizing inside an inactive `#if` block). The flag is
consulted through `Lexer::getDiagnosticSink`, which returns null
instead of the real sink when the flag is set, so the scan-time
diagnostic sites that go through that accessor are suppressed. The
malformed-UTF-8 diagnostic is an exception: it reports through
`lexer->m_sink` directly, so it still fires inside an inactive branch.

The lexer handles several C-isms:

- Backslash line continuations. When the lexer consumes a
  continuation inside a lexeme it sets `m_hasLineSplice`, and
  `Lexer::_getLogicalSpelling` produces the logical spelling by
  dropping each splice (`_getLineSpliceEnd`). The token's `SourceLoc`
  still maps back to the original physical line, and the physical
  spelling keeps the splice.
- No distinction between identifiers and keywords. Every keyword token
  arrives at the parser as `TokenType::Identifier` (the `Identifier`
  class in
  [lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua));
  the parser resolves the keyword status via lookup, as described in
  [02-parse-ast.md](02-parse-ast.md). `Lexer::_readLexeme` attaches an
  interned `Name*` to `Identifier` and `CompletionRequest` lexemes when
  the lexer has a `NamePool`.
- Numeric, string, and character literal text is kept undecoded in the
  token's spelling (`getLogicalSpelling` has the backslash-newline
  continuations removed). The lexer scans the literal's extent but does not
  decode its value; value extraction is deferred to the helpers below.
- Non-ASCII input is decoded as UTF-8 by the byte-level `_advance`
  helper in
  [slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp),
  which folds a valid multi-byte sequence into a single code point that
  the identifier rule accepts. A malformed sequence is diagnosed as
  `invalidUtf8ByteSequence` (offending bytes in hex) and substituted
  with a space, so a bad byte terminates the current token. `_advance`
  stops at the first invalid continuation byte rather than consuming
  it, so recovery resumes at the start of the next character.

### Literal scanning and value extraction

The lexer separates *scanning* a literal (recording its extent as raw
token text) from *decoding* its value. Scanning finds where the
literal ends plus a few purely syntactic checks (`invalidDigitForBase`,
`octalLiteral`, `quoteCannotBeDelimiter`), while the literal's *meaning*
is deferred. Of those three checks only
`octalLiteral` is a warning: scanning continues into
`_lexNumber(lexer, 8)`, so `017` still yields a usable base-8 literal
token ([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
lines 2164-2166). `invalidDigitForBase` (line 550) and
`quoteCannotBeDelimiter` (line 1806) are errors.

Scanning happens in the lex driver. `_lexStringLiteralBody(lexer, char quote)`
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
line 1730) handles both `"..."` and `'...'`; the closing quote
character is the parameter, so there is no separate
character-literal mode. Its only escape handling is stepping over
`\'`, `\"`, and `\\` so that an escaped quote does not falsely end the
token — it does not attempt to recognize octal, hex, or Unicode escape
forms. Accordingly the only diagnostics it raises are the two failures
that prevent finding an end at all, `endOfFileInLiteral` and
`newlineInLiteral`, plus `illegalCharacterHex` for an embedded NUL byte,
which it skips so the rest of the input is still lexed. Raw string literals are scanned separately by
`_lexRawStringLiteralBody` (line 1791), which looks for the matching
`)delimiter"` and performs no escape processing at all.

Decoding into a value is done on demand by the helper routines declared
in [slang-lexer.h](../../../../source/compiler-core/slang-lexer.h):

- `getIntegerLiteralValue` — parses the integer, optionally returning
  the suffix, decimal-base flag, and an overflow flag.
- `getFloatingPointLiteralValue` — parses the floating-point value.
  This helper also *classifies the suffix*: it splits the token into a
  number part and a suffix part, maps the suffix to a
  `FloatingPointLiteralType` (`Half` for `h`/`hf`/`fh`, `Float` for an
  empty suffix or `f`, `Double` for `l`/`lf`/`fl`, each in either
  case), and rounds the parsed value to that type's precision and
  range. The same enum reports the two malformed cases,
  `BadSignificand` and `BadSuffix`, with `outErrorContent` carrying the
  offending text; the parser's `parseFloatingPointLiteralExpr`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  9582) turns them into `InvalidFloatingPointLiteralNumber` and
  `InvalidFloatingPointLiteralSuffix` (lines 9616-9623), the only
  caller in the watched sources. `outIsOutOfRange` means the result is
  `0` (underflow) or `INFINITY` (overflow above the maximum for the
  *literal type*, not for `double`); `outPrecisionLost` is reported
  only for hex floats and only when the value is in range.
- `getStringLiteralTokenValue(token, sink)` — decodes escapes into the
  resulting bytes; `getFileNameTokenValue` is the variant for
  `#include`-style filenames, which does not process escapes.
- `getCharLiteralValue(token, sink)` — returns a 32-bit code point, or
  `-1` on failure (which is also diagnosed). This helper owns the
  one-character rule: it emits `illegalCharacterLiteral` for a body too
  short to hold a character (`''`) and again when the decode leaves
  unconsumed input, which is how a multi-character body is caught
  ([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
  lines 1659-1724).

An empty suffix classifies as `Float`, not `Double`, so the suffix
alone can decide whether a literal is representable:

```slang
double a = 1e300lf; // Double: stays finite
float b = 1e300;    // Float: out of range, decodes to INFINITY
```

`1e300` is far above the `float` maximum
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
lines 1272-1284, and line 1331 for the `float` parse).

Literal-value errors are reported at decode time through the helpers'
`DiagnosticSink*`. Escape handling is centralized in `_decodeStringEscape`
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)
line 1439), which takes the sink and the token's `SourceLoc` and
diagnoses its own failures (`invalidStringEscape` for an unknown escape
letter, a digitless or unterminated `\x{...}` / `\u{...}` form, or an
overflowing value; `invalidUnicodeStringEscape` when `\u` does not have
exactly 4 hex digits or `\U` does not have exactly 8) before returning
`-1`. The grammar is: octal (`\NNN`), hex (`\xNN`, any number of digits), and the Unicode
escapes `\uNNNN` (4 hex digits), `\UNNNNNNNN` (8 hex digits), and
`\u{...}` (braced, up to 32 bits). In string literals, `\xNN` maps to a
single byte while Unicode code-point escapes are encoded as UTF-8
(via `encodeUnicodePointToUTF8`). `getStringLiteralTokenValue` copies
bare non-escape bytes through without re-checking UTF-8, since
`_advance` already diagnosed malformed sequences while scanning; in
character literals the body is re-decoded with `getUnicodePointFromUTF8`
and malformed UTF-8 is rejected again. The diagnostics are defined in
[slang-lexer-diagnostic-defs.h](../../../../source/compiler-core/slang-lexer-diagnostic-defs.h).

### What the lexer does *not* do

- It does not classify keywords (deferred to lookup).
- It does not evaluate literals during scanning (see above).
- It does not hand whitespace or comments to its caller as tokens. The
  `Lexer` offers three views of the same input:
  `readLexeme` / `readAllLexemes` return every raw token and every
  trivia lexeme (`WhiteSpace`, `NewLine`, `LineComment`,
  `BlockComment`) as separate `Lexeme`s, and `readAllMarkupLexemes`
  keeps only raw tokens and comments for documentation extraction;
  `readToken` / `readAllTokens` fold trivia into the adjacent `Token`
  as leading and trailing trivia, so a token stream holds only raw
  tokens plus the final `EndOfFile`; `readTokenWithNewlines` is the
  variant the preprocessor uses. Trailing trivia stops just after the
  first unescaped newline outside a comment, and the remaining trivia
  leads the next token. `readTokenWithNewlines` additionally returns
  each such newline as an `EndOfDirective` token, which is how the
  preprocessor finds the end of a directive line. The parser therefore
  never sees whitespace or comments, and `EndOfDirective` tokens do
  not survive preprocessing.

## Preprocessor

Implemented in
[source/slang/preprocessor/slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp);
public surface in
[slang-preprocessor.h](../../../../source/slang/preprocessor/slang-preprocessor.h).

The `Preprocessor` is configured through `PreprocessorDesc`, which
takes:

- a `DiagnosticSink*` for messages,
- a `NamePool*` for interning identifier text,
- a `TokenPool*`, which owns the tokens the preprocessor creates and
  must outlive them and any macro-definition tokens that the
  content-assist info records,
- an `ISlangFileSystemExt*` and `SourceManager*` for I/O,
- an optional `IncludeSystem*` for `#include` resolution
  ([slang-include-system.h](../../../../source/compiler-core/slang-include-system.h)),
- an optional `Dictionary<String, String>` of predefined macros,
- an optional `PreprocessorHandler*` (callbacks for
  end-of-translation-unit and file-dependency events),
- an optional `PreprocessorContentAssistInfo*`, used by the language
  server to collect code-assist information while preprocessing.

### Stack of input streams

The preprocessor maintains a stack of input streams: the original
source file at the bottom, with `#include`d files and macro expansions
pushed on top. Each `#include`d file gets its own `InputFile` with its
own lexer and `Conditional` state, so conditional skipping and
directive diagnostics are per-file. A file stream is a
`LexerInputStream`, which pre-reads one lookahead token with
`Lexer::readTokenWithNewlines` and shares the preprocessor's
`TokenPool`. Because that call returns line ends as `EndOfDirective`
tokens, a stream carries only raw tokens and line delimiters; the
helper `skipLineDelimiters` steps over the delimiters where the
preprocessor does not care about line structure, for example while it
looks for the `(` that follows a function-like macro name.

### Macro expansion

Macro definitions store a pre-lexed token sequence chopped into
`MacroDefinition::Op` entries; expansion replays those ops. A
parameter reference is compiled to a parameter op (`ExpandedParam`,
`UnexpandedParam`, or `StringizedParam`) carrying the parameter index.
At invocation, `MacroInvocation` replays the matching argument's token
range by index (`_getArgTokens`,
[slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)),
wrapping it in an `ExpansionInputStream` for the `ExpandedParam` case so
argument tokens are themselves macro-expanded — there is no per-invocation
environment of pseudo-macros.

An invocation whose argument count does not match the parameter list is
diagnosed with `WrongNumberOfArgumentsToMacro` and skipped, so it
contributes no tokens (lines 1819 and 1841); a variadic macro requires
only its non-variadic parameters and accepts any number of trailing
arguments. Expansion is self-suppressing rather than depth-limited:
every in-flight invocation is on a "busy" list, and
`_maybeBeginMacroInvocation` leaves the identifier unexpanded when
`MacroInvocation::isBusy` finds its macro there (lines 1405 and 1677).
A macro naming itself in its own body reaches the parser as a plain
identifier, neither re-expanded nor diagnosed; the same list breaks
mutual recursion across nested expansions. After a function-like
invocation's argument list is read, the busy list comes from the stream
that the closing `)` was read from (`getTopStream`), not from the
stream of the macro name or the stream the next token comes from;
those can already be popped or can lack an enclosing macro that is
still busy.

Inactive `#if` branches still flow through the lexer (so line
accounting stays correct), but their contents are not expanded; only
the conditional directives (`#if`, `#ifdef`, `#ifndef`, `#else`,
`#elif`, `#endif`) are evaluated inside an inactive block.

### Preprocessor directives

Directives are looked up by name in a callback table, so adding one is
a matter of registering a new callback in
[slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp).
The `kDirectives` table holds the C / HLSL-style set (`#if` and friends, `#include`,
`#define`, `#undef`, `#warning`, `#error`, `#line`, `#pragma`) plus
the Slang language-selection directives `#language` / `#lang` and the
GLSL directives `#version` / `#extension`.

Every directive consumes its own line, so none contributes tokens to
the output list. Of the four non-C entries, `#language` / `#lang`
(`HandleLanguageDirective`, line 4530) take an optional `slang` name
followed by a version —

```
#lang [slang] <version>
#language [slang] <version>
```

— and record the source language that `preprocessSource` returns
through its `SourceLanguageDirective` out-parameter (language, the
location of the first directive, and the Slang version) and the
version through `outLanguageVersion`
([slang-preprocessor.h](../../../../source/slang/preprocessor/slang-preprocessor.h)).
Only the first selection in a source segment is kept:
`_tryApplySourceLanguageDirective` (line 4453) diagnoses a later
directive naming a different language
(`ConflictingSourceLanguageDirectives`) or a different Slang version
(`ConflictingSlangLanguageVersionDirectives`), returns false, and
leaves the first selection and `languageVersion` in force. Combining
the selections of separately preprocessed primary files is done by
`_applySourceLanguageDirective` in
[slang-compile-request.cpp](../../../../source/slang/slang-compile-request.cpp)
(line 276), outside this document's scope.
The version operand is resolved by name: whether it arrived as an
identifier or an integer literal, its *text* is looked up by
`TypeTextUtil::findLanguageVersion`, where each version has several
spellings (`legacy` / `default` / `2018`, `2025` / `202a`, `2026` /
`202b` / `latest`, `202c` / `next`). So `#lang 2026`, `#lang 202b` and
`#lang latest` are the same directive. Only `slang` is accepted as the
optional language name; `glsl` is no longer recognized.

Which diagnostic an unusable operand produces depends on what the
parser can still infer about it, which is why there are three:

| Operand | Diagnostic |
| --- | --- |
| Neither an identifier nor an integer literal | `ExpectedIntegralVersionNumber` |
| An unrecognized identifier, with no `slang` name given | `UnknownLanguage` — with the language unspecified, the lone identifier is read as an attempt to name one |
| An unrecognized integer literal, or an unrecognized identifier *after* an explicit `slang` | `UnknownLanguageVersion` — the language is settled, so the token can only have been a version |

`#version` (line 4495) takes an integer and records GLSL as the
source language (through the same first-selection rule) when it names a
valid GLSL version; `#extension` (line 4433) is accepted and discarded.

`#pragma` dispatches on a second name through `kPragmaDirectives`
(line 4382), which holds two entries, `once` and `warning`.
`#pragma once` records the containing file's unique identity in
`pragmaOnceUniqueIdentities` (line 4212), and `HandleIncludeDirective`
returns early for a later `#include` resolving to that identity (line
3625). An unrecognized sub-directive is *not* an error:
`findPragmaDirective` falls back to `handleUnknownPragmaDirective`
(line 4182), which warns with `UnknownPragmaDirectiveIgnored` and skips
the line — unlike an unknown `#`-directive, which
`HandleInvalidDirective` (line 4614) reports as an error.

`#if` and `#elif` conditions go through a recursive-descent evaluator
whose value type is a plain signed `int` (`PreprocessorExpressionValue`,
line 2929); any non-zero result selects the branch. An identifier
naming no object-like macro evaluates to `0` after the
`UndefinedIdentifierInPreprocessorExpression` warning (line 3062).
`EvaluateInfixOp` (line 3139) applies the C++ operator directly; only
`/` and `%` check operands (a zero divisor is diagnosed and yields
`0`), so overflow of `+`, `-`, `*`, or `<<` is not diagnosed.

### `#include` resolution

`#include` strings are resolved by `IncludeSystem` from
[slang-include-system.cpp](../../../../source/compiler-core/slang-include-system.cpp),
which consults the `Linkage`'s search paths. For angle-form includes,
`HandleIncludeDirective`
([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp))
concatenates the raw tokens between `OpLess` and `OpGreater` into the
path string and selects `IncludeSystem::Mode::System`; quoted includes
take the path from a single `StringLiteral` token. Resolution returns a
`SourceFile`; the preprocessor then pushes a fresh input stream for
that file. The handler's `handleFileDependency` callback records dependencies.

### `#pragma warning` state across files

`#pragma warning(push/pop/disable/...)` state is tracked by a
`WarningStateTracker`
([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)),
which records, per diagnostic id, a timeline keyed on an absolute
source-location axis. Because each `__include`d file is preprocessed in
its own `preprocessSource` pass with a fresh `Preprocessor`, the
tracker carries a `persistedAbsoluteSourceLocCounter`: `preprocessSource`
seeds its `absoluteSourceLocCounter` from the persisted value at entry
and hands the advanced value back at exit, so the timeline's absolute
axis stays globally monotonic across files instead of every pass
restarting from 0 and colliding. A `SLANG_RELEASE_ASSERT` on the handed-back counter guards
monotonicity (e.g. against `uint32_t` wrap), since a violation would
silently mis-resolve `#pragma warning` state.

## Source-location preservation

Tokens emitted by macro expansion fall into three categories whose
source locations are chosen differently:

1. **Raw body tokens** — tokens copied verbatim from the macro
   definition. Their `SourceLoc` is the location of the corresponding
   token in the macro *definition*, replayed by
   `MacroInvocation::readToken`
   ([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)).
   No new `SourceView` is created for the invocation, so such a
   diagnostic points into the macro body rather than at the call site.
2. **Argument tokens** — tokens taken from the call-site argument
   list. `_getArgTokens` replays the recorded token range through a
   `PretokenizedInputStream` without rewriting anything (the
   `UnexpandedParam` and `ExpandedParam` cases, lines 2421 and 2439), so each keeps the `SourceLoc` it was physically lexed
   with at the invocation. A parameter used more than once replays the
   *same* location every time: given `#define TWICE(x) ((x) + (x))`, a
   diagnostic about the argument in `TWICE(undeclared)` points at
   `undeclared` in the invocation, not at either `(x)` in the body —
   where the category-1 rule would put it.
3. **Constructed tokens** — synthesized fresh, with three different
   source-location rules
   ([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)):
   - *Builtins* (`__LINE__`, `__FILE__`) are pushed by
     `_pushStreamForSourceLocBuiltin`, which gives the synthesized token
     `m_macroInvocationLoc`, attributing it to the invocation site (the
     reported line/file value, however, derives from the initiating
     top-level location).
   - *Stringized parameters* (`#x`) take the location of the `#` token
     in the macro *definition* (`m_macro->tokens.m_tokens[tokenIndex].loc`).
   - *Pasted tokens* (`x##y`) are re-lexed from a fresh
     `PathInfo::makeTokenPaste()` source view whose origin is the `##`
     token location (`tokenPasteLoc`).

This split lets diagnostics (see
[../cross-cutting/diagnostics.md](../cross-cutting/diagnostics.md))
point inside the macro body when the macro is at fault, while
argument tokens point at the call site. Only the pasted-token
case builds an initiating-location chain: when formatting a
diagnostic, `DiagnosticSink` walks `getInitiatingSourceLoc` for as
long as the view's `PathInfo::Type` is `TokenPaste`, emitting a
`seeTokenPasteLocation` note for each hop.

## Failure modes

- Invalid characters and malformed literals raise diagnostics in two
  phases. Scan-time errors go through the sink passed to the lexer's
  `initialize` (invalid character, malformed UTF-8, end-of-file or
  newline inside a literal, invalid digit for the base, legacy octal,
  bad raw-string delimiter). Value errors are decode-time, reported
  through the sink passed to the value-extraction helper: both `getStringLiteralTokenValue` and `getCharLiteralValue` report
  ill-formed escape syntax; string decoding additionally reports
  out-of-range code units and code points (`outOfRangeCodeUnit`,
  `outOfRangeCodePointForUtf8`), and character decoding reports the
  empty or multi-character body, while
  `getIntegerLiteralValue` reports
  `integerLiteralTooLargeForAnyType`. `getFloatingPointLiteralValue`
  takes no sink; it returns `BadSignificand` / `BadSuffix` and the
  parser chooses the diagnostic.
- Both phases funnel through the file-local `diagnose` helper in
  [slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp),
  which drops a null sink and stops forwarding once the sink's error
  count exceeds `kMaxLexErrorCount` (100), so a pathologically
  malformed file cannot flood the sink.
- With `kLexerFlag_SuppressDiagnostics` set (see Lexer flags above),
  the lexer still emits `TokenType::Invalid` tokens but suppresses
  scan-time diagnostics, except malformed UTF-8. A caller that later
  asks a value-extraction helper for a literal's value passes its own
  sink and will see the decode-time diagnostics.
- Preprocessor errors (unbalanced `#if`, unknown directive, missing
  include, cyclic include, a `#else` / `#elif` / `#endif` with no open
  conditional) likewise emit through the sink, and the preprocessor
  keeps going: a malformed directive is skipped to the end of its
  line, a failed `#include` returns from its handler, a bad macro
  invocation can expand to no tokens, and an unclosed conditional is
  diagnosed once per still-open conditional at end-of-file, as
  `EndOfFileInPreprocessorConditional`
  ([slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp)
  line 4773). The stray closer is a separate diagnostic,
  `DirectiveWithoutIf` (lines 3356, 3418, and 3475, in the `#else`,
  `#elif`, and `#endif` handlers); `CyclicInclude` fires
  when a resolved include is already open on the include stack (line
  3655), and that `#include` is skipped. The single `EndOfFile` token in
  the output is appended by `ReadAllTokens` only after the whole input
  stack has been popped; that function also drops `EndOfDirective` and
  `Invalid` tokens, so neither reaches the parser.

See [../cross-cutting/diagnostics.md](../cross-cutting/diagnostics.md)
for the diagnostic system.
