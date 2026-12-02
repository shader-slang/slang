# Lexemes and Tokens

Consider this declaration.

```slang
int val\
ue /* units */ = 1;
```

The parser needs the identifier spelled `value`.
A tool displaying the original declaration also needs the backslash, the newline, and the comment.

A lexeme covers one piece of the lexer input, such as an identifier, a run of spaces, or a comment.
Its *physical spelling* is the byte sequence from the input view, after file decoding.
Its *logical spelling* omits escaped newlines.
At a lexeme boundary, an escaped newline is part of the following lexeme's physical spelling.
Both spellings still contain literal delimiters and escape sequences. The literal parser decodes the value separately.

A token pairs a raw token lexeme with leading and trailing trivia.
When the lexer reads a token, it attaches trivia through the first unescaped newline after the raw lexeme.
A block comment remains one trivia lexeme even when it contains a newline.
Trivia after that first newline leads the next token, and any trivia left at the end of the file can lead EOF.
The documentation extractor reads lexemes directly because it searches comments by their positions in the input.

## Sharing and Ownership

Two occurrences of the same identifier can share a `LexemeObj`.
A `TokenObj` shares the raw object and the ordered trivia objects.
The lightweight `Lexeme` and `Token` values keep the object pointer, location, and logical whitespace flags.
During macro expansion, the preprocessor can change the flags while retaining the spelling and trivia from the macro definition.

The builder that owns the AST also owns the token pool.
Lexing, preprocessing, and any subsequent token construction can share that pool.
Standalone tools own a pool for as long as they use the lexemes they read.
Copying an occurrence does not extend the lifetime of its pool.

## Reading Tokens

`TokenReader::advanceIf<IdentifierToken>()` returns the identifier and advances when it matches.
On a mismatch it returns an empty value and leaves the reader in place.
EOF is a real token and can be distinguished from an empty result.

The preprocessor uses the lexer entry point that also returns line delimiters.
The lexer reports a newline in stream order so the preprocessor can apply directive logic at the same point as it does when reading separate newline lexemes.
The same newline also remains in the adjacent token's trivia.

Compiled modules store a token's kind, location, flags, and logical spelling.
A loaded token uses that spelling for both forms and has empty trivia.

## Generating the Type Definitions

The hierarchy is declared in `source/compiler-core/lexeme-defs.lua`.
Fiddle emits the tags, type ranges, and C++ wrappers from templates in that directory.
The output is checked in under `generated/source/compiler-core/` because Fiddle itself uses the lexer.

To refresh the outputs, build the `regenerate-lexeme-definitions` target and commit the updated snapshots with the schema or template changes.
