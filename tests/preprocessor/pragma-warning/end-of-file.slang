//TEST:SIMPLE(diag=CHECK):-E

// The input ends where the preprocessor expects a `;` or a `)` in the
// `#pragma warning` directive below. The token that the preprocessor finds there
// is the EOF token, and the diagnostic names the kind of that token. The EOF
// token has an empty spelling, so a diagnostic that quoted the spelling of the
// token would name nothing.
//
// The directive is the last line of this file, and no newline follows it, although
// `.editorconfig` asks editors to end a `.slang` file with one. With a newline after
// the directive, this test would repeat `end-of-line.slang`. An annotation with carets
// has to follow the line that it describes, so these annotations have none and come first.

//CHECK: unexpected token
//CHECK: unexpected end of file

#pragma warning(disable: