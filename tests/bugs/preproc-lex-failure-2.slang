//DIAGNOSTIC_TEST:SIMPLE(diag=diag):-E
//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-E

// Test that diagnostics appear for invalid tokens.

#if 1
// Octal warning
000
/*diag:
^^^ '0' prefix indicates octal literal
*/
/// Unclosed string literal
"Hello!
//diag:^ newline in literal
#else
Hello
#endif
// CHECK: 000 "Hello!
