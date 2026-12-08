//TEST:SIMPLE(filecheck=CHECK):-E -Itests/preprocessor/include-operand

// An angle-bracket include operand is assembled from the tokens between `<`
// and `>`, with each run of whitespace or comment contributing a single
// space, so this opens a file literally named `with space.h`.

#include <with space.h>

// CHECK: kIncludeOperandWithSpace

// A block comment inside the operand is treated like whitespace: it
// contributes one space, so this opens the same `with space.h` file.

#include <with/**/space.h>

// CHECK: kIncludeOperandWithSpace

// A literal `<...>` operand is never macro-expanded, so this opens
// simple.h even though `simple` is defined as a macro.

#define simple dummy

#include <simple.h>

// CHECK: kIncludeOperandSimple
