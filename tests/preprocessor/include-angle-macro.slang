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
