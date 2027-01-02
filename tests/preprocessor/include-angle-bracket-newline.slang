//TEST:SIMPLE(diag=diag):-E -Itests/preprocessor
//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-E -Itests/preprocessor

// The preprocessor reads the path of an `#include <...>` directive from the line of
// the directive only. The `#include` line below has no `>`, so the preprocessor reports
// that the `>` is missing. The preprocessor does not continue the path with the
// `.h>` line below; a path made from the `#include` line and the `.h>` line would
// name the existing file `include-a.slang.h`, and the preprocessor would report no error.
//
// The first run of this test checks the diagnostic. The second run checks that
// the tokens of the `.h>` line are in the output of the preprocessor, which shows
// that the preprocessor did not read them as part of the directive.

#include <include-a.slang
//diag:                  ^ preprocessor parse error
//diag:                  ^ expected ''>'' in 'include' directive
.h>

//CHECK: . h >
