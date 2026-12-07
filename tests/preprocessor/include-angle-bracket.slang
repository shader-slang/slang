//TEST:SIMPLE: -Itests/preprocessor
//TEST:SIMPLE: -DSPLICED_INCLUDE -Itests/preprocessor
//TEST:SIMPLE(diag=diag): -DSPLIT_INCLUDE -Itests/preprocessor -E
// #include support

int foo() { return 0; }

#if defined(SPLIT_INCLUDE)
#include <include-a.
//diag:             ^ preprocessor parse error
//diag:             ^ expected ''>'' in 'include' directive
slang.h>
#elif defined(SPLICED_INCLUDE)
#include <include-a.\
slang.h>
#else
#include <include-a.slang.h>
#endif

int baz() { return bar(); }
