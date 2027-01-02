//TEST:SIMPLE(diag=CHECK):-E

// The line of the `#pragma warning` directive below ends where the preprocessor
// expects a `;` or a `)`. The token that the preprocessor finds there is the
// `EndOfDirective` token for the end of the line, and the diagnostic names the
// kind of that token. An `EndOfDirective` token has an empty spelling, so a
// diagnostic that quoted the spelling of the token would name nothing.

#pragma warning(disable:
//CHECK:                ^ unexpected token
//CHECK:                ^ unexpected end of line
