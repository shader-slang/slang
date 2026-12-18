//TEST:SIMPLE(diag=CHECK):

// An optional constraint does not take part in overload ranking, so two candidates that differ
// only in their optional constraints are equally good, and a call that both accept is ambiguous.

// `IThing` is the interface that the optional constraints below name.
interface IThing
{
    int get();
}

// `IDerivedThing` inherits from `IThing`, so a type that conforms to it conforms to `IThing`
// through one inheritance step.
interface IDerivedThing : IThing
{
}

// `Direct` conforms to `IThing` itself.
struct Direct : IThing
{
    int get() { return 1; }
}

// `Derived` conforms to `IDerivedThing`, and through it to `IThing`.
struct Derived : IDerivedThing
{
    int get() { return 2; }
}

// `Plain` conforms to neither interface.
struct Plain
{
    int value;
}

// The optional constraint is satisfied in the call below.
int satisfied<T>(T x) where optional T : IThing { return 1; }
/*CHECK:
    ^^^^^^^^^ candidate: func satisfied<Direct>(Direct) -> int
*/
int satisfied<T>(T x) { return 2; }
/*CHECK:
    ^^^^^^^^^ candidate: func satisfied<Direct>(Direct) -> int
*/

// The optional constraint is unsatisfied in the call below.
int unsatisfied<T>(T x) where optional T : IThing { return 1; }
/*CHECK:
    ^^^^^^^^^^^ candidate: func unsatisfied<Plain>(Plain) -> int
*/
int unsatisfied<T>(T x) { return 2; }
/*CHECK:
    ^^^^^^^^^^^ candidate: func unsatisfied<Plain>(Plain) -> int
*/

// Both optional constraints are satisfied in the call below. The conformance of `Derived` to
// `IThing` takes one more step than its conformance to `IDerivedThing`.
int bothSatisfied<T>(T x) where optional T : IThing { return 1; }
/*CHECK:
    ^^^^^^^^^^^^^ candidate: func bothSatisfied<Derived>(Derived) -> int
*/
int bothSatisfied<T>(T x) where optional T : IDerivedThing { return 2; }
/*CHECK:
    ^^^^^^^^^^^^^ candidate: func bothSatisfied<Derived>(Derived) -> int
*/

// Both candidates of each overload set accept the call that `test` makes to it, so every call
// below is diagnosed as ambiguous.
void test(Direct direct, Derived derived, Plain plain)
{
    satisfied(direct);
//CHECK:     ^ ambiguous call to 'satisfied' with arguments of type (Direct)

    unsatisfied(plain);
//CHECK:       ^ ambiguous call to 'unsatisfied' with arguments of type (Plain)

    bothSatisfied(derived);
//CHECK:         ^ ambiguous call to 'bothSatisfied' with arguments of type (Derived)
}
