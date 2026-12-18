//TEST:SIMPLE(diag=diag):-E -Itests/preprocessor
//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-E -Itests/preprocessor

// Joining the two lines would name the existing include-a.slang.h file.
#include <include-a.slang
//diag:                  ^ preprocessor parse error
//diag:                  ^ expected ''>'' in 'include' directive
.h>

//CHECK: . h >
