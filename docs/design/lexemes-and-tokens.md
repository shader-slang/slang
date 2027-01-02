# Lexemes and Tokens

Consider this declaration.

```slang
int val\
ue /* units */ = 1;
```

The parser needs the identifier spelled `value`.
A tool displaying the original declaration also needs the backslash, the newline, and the comment.

A lexeme covers one piece of the lexer input, such as an identifier, a run of spaces, or a comment.
Whitespace and comments are _trivia_.
Identifiers, literals, and punctuation are examples of _raw tokens_.

The _physical spelling_ of a lexeme is the byte sequence from the input view, after file decoding.
The _logical spelling_ omits escaped newlines.
At a lexeme boundary, an escaped newline is part of the following lexeme's physical spelling.
Both spellings still contain literal delimiters and escape sequences.
The literal parser decodes the value separately.

A token pairs a raw token lexeme with leading and trailing trivia.
Trailing trivia stops at the next raw lexeme or just after the first unescaped newline outside a comment, whichever comes first.
A block comment remains one trivia lexeme even when it contains a newline.
Trivia after that first newline leads the next token, and any trivia left at the end of the file can lead EOF.
The documentation extractor reads lexemes directly because it searches comments by their positions in the input.

## Storing Tokens and Trivia

The preprocessor needs token kinds and spellings to handle directives and expand macros.
Most of those operations can use the tokens without inspecting individual whitespace and comments.
The preprocessor reads through `Lexer::readTokenWithNewlines`, which scans the input without interning a lexeme for each piece of trivia or making an array for each token's trivia up front.

The lexer records the physical spelling and trivia of each raw token, including EOF, as ranges of bytes in the decoded input view.
One block stores these ranges for consecutive tokens.
Each token carries the source location of its physical spelling.
Subtracting the start location of the view gives the byte offset where that spelling begins.
The block stores the length of that spelling and the offsets where the token's leading trivia begins and its trailing trivia ends.
In the example, the physical spelling of `value` covers the bytes from `val` through `ue`, including the line splice.
The identifier's trailing trivia covers the bytes after `ue` up to `=`.
The lexer stores a separate logical spelling, `value`, in the pool because removing the line splice changes the bytes.

Clients can read a token's kind, name, spellings, and location directly.
A client that needs the raw lexeme can ask the owning `TokenPool` to materialize it.
To iterate over the individual trivia lexemes, the client asks the pool to materialize the leading or trailing trivia.
For a token recorded by byte range, each request for nonempty trivia rescans that range and stores a new list of pointers to interned lexemes in the pool.

Some operations, such as synthesizing a token, produce interned records directly.
Two lexeme occurrences share a `LexemeObj` when the kind, both spellings, and name pointer match.
The spliced identifier in the example can have the same interned name as an unbroken `value`, but the physical spellings require different lexeme records when interned.
Two tokens with interned records share a `TokenObj` when their raw lexeme record and both ordered lists of trivia records match.
During macro expansion, the preprocessor can change a token's flags while retaining the spelling and trivia from the macro definition.

## Ownership

The builder that owns the AST also owns the token pool.
Lexing, preprocessing, and subsequent token construction can share that pool.
The pool retains the blob that owns the decoded input so it can read the bytes after the scan.
When decoding returns the caller's UTF-8 blob, `SourceFile` checks whether the blob owns its buffer.
If `SourceFile` cannot establish ownership, it copies the bytes into a blob that owns them.
Tokens represented by byte ranges borrow their names from a dictionary that the pool retains.
For interned lexemes, the pool retains each name directly.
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

Newlines within a raw string or block comment are part of the spelling of that lexeme.
The lexer reads CRLF and LFCR as one newline each.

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
