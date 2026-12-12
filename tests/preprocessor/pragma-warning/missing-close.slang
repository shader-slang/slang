//TEST:SIMPLE(diag=diag):

// The preprocessor reports the missing closing parenthesis at the line break before `after`.
#pragma warning(disable: 39001
//diag:                       ^ unexpected token
//diag:                       ^ unexpected end of directive

int after;
