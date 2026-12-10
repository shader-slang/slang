//TEST:SIMPLE(diag=CHECK): -no-codegen

// A deinitializer is the first step of destroying an object of a class. Nothing calls it but
// the destruction of the object, so only a class declares one, a class declares one at most,
// it is not `static`, it has no visibility, and a program cannot name it. Its body is the body
// of a function that returns nothing and throws no error.
// `tests/diagnostics/class-deinit-syntax.slang` covers the forms that the parser rejects.

class Guard
{
    int id;

    __init(int i) { id = i; }

    // A deinitializer may leave early with a plain `return`.
    __deinit
    {
        if (id == 0)
            return;
        id = 0;
    }
}

class TwoDeinitializers
{
    int id;

    __deinit
/*CHECK:
    ^^^^^^^^ the first `__deinit` is declared here
*/
    {
    }

    __deinit
/*CHECK:
    ^^^^^^^^ E30446
    ^^^^^^^^ this class already declares a `__deinit`
*/
    {
    }
}

// A modifier that lets two functions of the same name coexist does not make room for a
// second deinitializer.
class TwoDeinitializersWithModifier
{
    int id;

    __prefix __deinit
/*CHECK:
             ^^^^^^^^ the first `__deinit` is declared here
*/
    {
    }

    __deinit
/*CHECK:
    ^^^^^^^^ E30446
    ^^^^^^^^ this class already declares a `__deinit`
*/
    {
    }
}

class StaticDeinitializer
{
    int id;

    static __deinit
/*CHECK:
    ^^^^^^ E30447
    ^^^^^^ `__deinit` runs on the object that is being destroyed, so it cannot be `static`
*/
    {
    }
}

// No code can refer to a deinitializer, so it has no visibility to declare.
public class PublicDeinitializer
{
    int id;

    public __deinit
/*CHECK:
    ^^^^^^ E30448
    ^^^^^^ no code can refer to `__deinit`, so a visibility modifier has nothing to restrict
*/
    {
    }
}

class PrivateDeinitializer
{
    int id;

    private __deinit
/*CHECK:
    ^^^^^^^ E30448
    ^^^^^^^ no code can refer to `__deinit`, so a visibility modifier has nothing to restrict
*/
    {
    }
}

struct Value
{
    int id;

    __deinit
/*CHECK:
    ^^^^^^^^ E30445
    ^^^^^^^^ `__deinit` can only be declared in the body of a class
*/
    {
    }
}

interface IThing
{
    __deinit
/*CHECK:
    ^^^^^^^^ E30445
    ^^^^^^^^ `__deinit` can only be declared in the body of a class
*/
    {
    }
}

// An extension cannot add a deinitializer to a class, because the deinitializer is part of
// how the class itself is destroyed.
extension Guard
{
    __deinit
/*CHECK:
    ^^^^^^^^ E30445
    ^^^^^^^^ `__deinit` can only be declared in the body of a class
*/
    {
    }
}

__deinit
/*CHECK:
^^^^^^^^ E30445
^^^^^^^^ `__deinit` can only be declared in the body of a class
*/
{
}

// A deinitializer has no name that a program can write, so nothing can call it.
void callDeinitializer(Guard guard)
{
    guard.__deinit();
/*CHECK:
          ^^^^^^^^ member not found
          ^^^^^^^^ '__deinit' is not a member of 'Guard'.
*/
}

enum GuardError
{
    Failed,
}

void mayThrow() throws GuardError
{
    throw GuardError.Failed;
}

class ThrowingDeinitializer
{
    int id;

    __deinit
    {
        try mayThrow();
/*CHECK:
        ^^^ uncaught 'try' in non-throwing function
        ^^^ the current function or environment is not declared to throw any errors, but the 'try' clause is not caught
*/
    }
}

class DeinitializerWithResult
{
    int id;

    __deinit
    {
        return 1;
/*CHECK:
               ^ type mismatch in expression
               ^ expected an expression of type 'void', got 'int'
               ^ explicit conversion from 'int' to 'void' is possible
*/
    }
}

// The body of a deinitializer may declare what the body of a function may, so it cannot
// declare a function.
class DeinitializerWithNestedFunction
{
    int id;

    __deinit
    {
        void helper() {}
/*CHECK:
             ^^^^^^ E30102
             ^^^^^^ function is not allowed here.
*/
        id = 0;
    }
}
