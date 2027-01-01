//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin the gates on the enum-to-tag decay in generic argument inference
// (shader-slang/slang#14722):
//  * The decay only applies to built-in interfaces. Two user-interface shapes
//    pin this from both sides. `IFoo` is an interface that the enum's tag
//    type does not conform to, so the join fails regardless of the gate.
//    `IInteger` is an interface that the tag type does conform to
//    transitively — without the `[builtin]` gate the retry would nominate
//    `int` and the call would be silently accepted, so this case is what
//    actually discriminates the gate.
//  * Inference only nominates a candidate; argument coercion remains the sole
//    arbiter of whether the call applies. In the default Slang dialect an enum
//    is implicitly convertible only to its tag type, so a
//    `__BuiltinFloatingPointType` constraint on an `int`-tagged enum must
//    fail exactly like the equivalent implicit conversion fails — and with
//    the same diagnostic, since the call is rejected at the same coercion.
//  * The decay never rewrites a type argument that no value argument will
//    arbitrate. A default generic argument is not a call-site inference:
//    `Holder<>` and `Holder<E>` below are the same specialization, and both
//    must fail conformance rather than silently specializing with the tag
//    type.
//  * A cyclic enum base still produces the cyclic-reference diagnostic, not
//    a crash: pinned in enum-cyclic-builtin-base-14722.slang (a fatal
//    diagnostic, so it cannot share this file).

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

struct Holder<T = E> where T : __BuiltinIntegerType { T value; }

[numthreads(1, 1, 1)]
void computeMainDefaults()
{
    Holder<> h;
/*CHECK:
    ^^^^^^ type argument doesn't conform to interface
    ^^^^^^ type argument 'E' does not conform to the required interface '__BuiltinIntegerType'
*/
    Holder<E> h2;
/*CHECK:
    ^^^^^^ type argument doesn't conform to interface
    ^^^^^^ type argument 'E' does not conform to the required interface '__BuiltinIntegerType'
*/
}

T usePublicIface< T : IInteger >( T value) { return value; }
/*CHECK:
  ^^^^^^^^^^^^^^ see declaration of func usePublicIface<T> -> T
*/

[numthreads(1, 1, 1)]
void computeMainPublicIface()
{
    let i = usePublicIface(E.A);
//CHECK:                  ^ type argument doesn't conform to interface
//CHECK:                  ^ type argument 'E' does not conform to the required interface 'IInteger'
}

// A type parameter can also reach SolvedOrdinaryArg through witness-shape
// facet discovery, with no value argument of its own. The nomination still
// fires there, and stays sound because every witness is re-proved after the
// rewrite: the dependent `B : IBox<T>` is checked against the nominated tag
// and the ill-typed call is rejected rather than silently accepted.
interface IBox<T> { T get(); }
struct IntBox : IBox<E> { E get() { return E.A; } }

T unbox<T : __BuiltinIntegerType, B : IBox<T>>(B b) { return b.get(); }
/*CHECK:
  ^^^^^ see declaration of func unbox<T, B> -> T
*/

[numthreads(1, 1, 1)]
void computeMainFacetDiscovery()
{
    let y = unbox(IntBox());
//CHECK:         ^ type argument doesn't conform to interface
//CHECK:         ^ type argument 'IntBox' does not conform to the required interface 'IBox<int>'
}

