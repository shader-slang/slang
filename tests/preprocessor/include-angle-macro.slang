//TEST:SIMPLE(filecheck=CHECK):-E -Itests/preprocessor/include-operand

// The operand of an include can come from a macro: if the macro expands to
// `<` followed by tokens and a closing `>`, the header name is formed from
// that expanded token sequence, like C and C++ [cpp.include].

#define HEADER <simple.h>

#include HEADER

// CHECK: kIncludeOperandSimple

// Macros nested inside the operand are expanded before the header name is
// formed.

#define DIR simple
#define NESTED <DIR.h>

#include NESTED

// CHECK: kIncludeOperandSimple

// Whitespace inside a macro-provided operand is preserved the same way as
// in a literal one: the body's tokens keep their `AfterWhitespace` flags,
// so this opens `with space.h`.

#define SPACE_HEADER <with space.h>

#include SPACE_HEADER

// CHECK: kIncludeOperandWithSpace

// A macro can also provide the quoted-string form of the operand.

#define STR_HEADER "simple.h"

#include STR_HEADER

// CHECK: kIncludeOperandSimple
