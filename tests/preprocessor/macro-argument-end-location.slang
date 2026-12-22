//TEST:SIMPLE(diag=diag,exit-code=0):-E

#define B(x) x
#define OPEN B(
#define ID(x) x

// Expanding OPEN starts a call to B inside the argument to ID. The argument
// reader reaches EOF at ID's closing parenthesis before B can find its own.
int v = ID(OPEN 2);
/*diag:
                 ^ macro invocation syntax error
                 ^ expected '')'' in macro invocation
*/
