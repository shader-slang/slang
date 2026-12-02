//DIAGNOSTIC_TEST:SIMPLE(diag=diag): -Itests/preprocessor/include-operand

// An angle-bracket operand that reaches the end of the line without a
// closing `>` is diagnosed at that line instead of silently consuming the
// rest of the file. A `//` sequence inside an operand has the same effect:
// it comments out the rest of the line, including any `>` after it, so the
// operand is always diagnosed as missing its closing `>`.

#include <simple.h
//diag:           ^ preprocessor parse error
//diag:           ^ expected ''>'' in 'include' directive

#include <with//space.h>
//diag:                 ^ preprocessor parse error
//diag:                 ^ expected ''>'' in 'include' directive

// The same applies when the operand comes from a macro.

#define HEADER <simple.h

#include HEADER
//diag:        ^ preprocessor parse error
//diag:        ^ expected ''>'' in 'include' directive
