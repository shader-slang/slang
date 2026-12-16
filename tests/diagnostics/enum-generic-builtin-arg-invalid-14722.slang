//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin the two gates on the enum-to-tag decay in generic argument inference
// (shader-slang/slang#14722):
//  * The decay only applies to built-in interfaces. A user interface that the
//    enum's tag type happens to conform to does not license inferring the tag
//    type — the enum itself must conform, and it does not.
//  * Inference only nominates a candidate; argument coercion remains the sole
//    arbiter of whether the call applies. In the default Slang dialect an enum
//    is implicitly convertible only to its tag type, so a
//    `__BuiltinFloatingPointType` constraint on an `int`-tagged enum must
//    fail exactly like the equivalent implicit conversion fails — and with
//    the same diagnostic, since the call is rejected at the same coercion.

interface IFoo { int getFoo(); }

T useUserIface< T : IFoo >( T value) { return value; }
/*CHECK:
  ^^^^^^^^^^^^ see declaration of func useUserIface<T> -> T
*/
T useFloat< T : __BuiltinFloatingPointType >( T value) { return value; }

enum E : int { A, B, C }

[numthreads(1, 1, 1)]
void computeMain()
{
    let u = useUserIface(E.A);
//CHECK:                ^ type argument doesn't conform to interface
//CHECK:                ^ type argument 'E' does not conform to the required interface 'IFoo'
    let x : float = E.A;
//CHECK:              ^ type mismatch in expression
//CHECK:              ^ expected an expression of type 'float', got 'E'
    let f = useFloat(E.A);
//CHECK:               ^ type mismatch in expression
//CHECK:               ^ expected an expression of type 'float', got 'E'
}
