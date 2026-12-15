# Lexemes and Tokens

Consider this declaration.

```slang
int val\
ue /* units */ = 1;
```

The parser needs the identifier spelled `value`.
A tool displaying the original declaration also needs the backslash, the newline, and the comment.

A lexeme covers one piece of the lexer input, such as an identifier, a run of spaces, or a comment.
Whitespace and comments are *trivia*.
Identifiers, literals, and punctuation are examples of *raw tokens*.

The *physical spelling* of a lexeme is the byte sequence from the input view, after file decoding.
The *logical spelling* omits escaped newlines.
At a lexeme boundary, an escaped newline is part of the following lexeme's physical spelling.
Both spellings still contain literal delimiters and escape sequences.
The literal parser decodes the value separately.

A token pairs a raw token lexeme with leading and trailing trivia.
Trailing trivia stops at the next raw lexeme or just after the first unescaped newline outside a comment, whichever comes first.
A block comment remains one trivia lexeme even when it contains a newline.
Trivia after that first newline leads the next token, and any trivia left at the end of the file can lead EOF.
The documentation extractor reads lexemes directly because it searches comments by their positions in the input.

## Sharing and Ownership

The preprocessor reads the compiler's input through `Lexer::readTokenWithNewlines`.
That reader records ordinary tokens as ranges of bytes from the input view.
A block of consecutive tokens shares one pointer into that input.
Each token keeps its source location, and the block records the length of its physical spelling and the boundaries around its trivia.
In the example, the token for `value` covers the bytes from `val` through `ue`.
The bytes between the end of `ue` and the next token's boundary contain the space, comment, and following space.

When a caller needs the raw lexeme or individual trivia, it uses the owning `TokenPool` to materialize them.
The pool scans only the requested trivia range and owns the resulting list.
The token itself can still return its kind, name, spellings, and source location without allocating.
A token with an escaped newline points to a scrubbed logical spelling owned by the pool.

When lexemes are requested individually or tokens are synthesized, occurrences can share a `LexemeObj` if the kind, both spellings, and name pointer match.
The spliced identifier in the example can have the same interned name as an unbroken `value`, but their physical spellings differ.
Tokens stored this way share a `TokenObj` when their raw lexeme object and both ordered trivia lists match.
During macro expansion, the preprocessor can change a token's flags while retaining the spelling and trivia from the macro definition.

The builder that owns the AST also owns the token pool.
Lexing, preprocessing, and subsequent token construction can share that pool.
The pool retains the decoded input buffer and the dictionary that owns the interned names used by range-backed tokens.
`SourceFile` takes a copy when the input blob's ownership is unknown, so retaining the compiler's blob keeps the source bytes alive.
Standalone tools own a pool for as long as they use the lexemes they read.
Copying an occurrence does not extend the lifetime of its pool.

## Reading Tokens

`TokenReader::advanceIf<IdentifierToken>()` returns the identifier and advances when it matches.
On a mismatch it returns an empty value and leaves the reader in place.
EOF is a real token and can be distinguished from an empty result.
Once the reader reaches the end of its range, `advanceToken()` returns the same EOF occurrence on each call.

The preprocessor uses the lexer entry point that also returns line delimiters.
The lexer reports a newline in stream order so the preprocessor can apply directive logic at the same point as it does when reading separate newline lexemes.
Each line delimiter is an `EndOfDirective` token, which the lexer returns for a `NewLine` trivia lexeme.
A line delimiter has an empty spelling, because the bytes of its `NewLine` trivia lexeme are in the trivia of an adjacent raw token.
All of the line delimiters that the lexer creates in one token pool share one `TokenObj`, and each of them has the location of its `NewLine` trivia lexeme and flags that describe what precedes that lexeme.

In `x\n\ny`, the first newline trails `x` and appears in the stream after it.
The second leads `y` and appears in the stream before it.

Compiled modules store a token's kind, location, flags, and logical spelling.
A loaded token uses that spelling for both forms and has empty trivia.

## Generating the Type Definitions

The hierarchy is declared in `source/compiler-core/lexeme-defs.lua`.
Fiddle emits the tags, type ranges, and C++ wrappers from templates in that directory.
The tags for all members of a category are consecutive, so `is<NumericLiteralToken>()`, for example, needs one range test.
The output is checked in under `generated/source/compiler-core/` because Fiddle itself uses the lexer.

To refresh the outputs, build the `regenerate-lexeme-definitions` target and commit the updated snapshots with the schema or template changes.
