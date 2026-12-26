//TEST:SIMPLE(diag=CHECK):-target cpp -std 202c

// Checks the errors of the loop `for (x in sequence)`. The loop requires that the type of the
// sequence conforms to `IEnumerable<T>` for exactly one `T`, and it reports a sequence of
// another type once, at the sequence.

// A type that has the two methods of `IEnumerable<int>` and does not conform to it.
struct Lookalike
{
    typealias Cursor = int;
    int makeCursor() { return 0; }
    Optional<int> readAndMoveNext(inout int cursor) { return none; }
}

// A type that conforms to `IEnumerable<T>` for two types `T`.
struct IntsAndFloats : IEnumerable<int>, IEnumerable<float>
{
    typealias Cursor = int;
    int makeCursor() { return 0; }
    Optional<int> readAndMoveNext(inout int cursor) { return none; }
}

// A type that conforms to `IEnumerable<int>`.
struct Countdown : IEnumerable<int>
{
    int first;

    typealias Cursor = int;
    int makeCursor() { return first; }
    Optional<int> readAndMoveNext(inout int cursor)
    {
        if (cursor <= 0)
            return none;
        cursor--;
        return cursor + 1;
    }
}

ConstantBuffer<Countdown> gCountdown;

void notEnumerable()
{
    for (x in 5)
//CHECK:      ^ the sequence of a 'for'-'in' loop does not conform to 'IEnumerable<T>'
//CHECK:      ^ a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>', and type 'int' does not
    {
    }
}

// The loop does not go by the names of the methods: a type that has them and does not
// conform to the interface is no sequence.
void methodsWithoutConformance(Lookalike sequence)
{
    for (x in sequence)
//CHECK:      ^^^^^^^^ the sequence of a 'for'-'in' loop does not conform to 'IEnumerable<T>'
//CHECK:      ^^^^^^^^ a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>', and type 'Lookalike' does not
    {
    }
}

// The loop requires the conformance of the type of the sequence itself. A member reference
// such as `sequence.first` dereferences a pointer on its way to the member, and the loop does
// not: a pointer to a sequence is no sequence, and `*sequence` names the one it points to.
void pointerToSequence(Countdown* sequence)
{
    for (x in sequence)
//CHECK:      ^^^^^^^^ the sequence of a 'for'-'in' loop does not conform to 'IEnumerable<T>'
//CHECK:      ^^^^^^^^ a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>', and type 'Ptr<Countdown
    {
    }

    for (x in *sequence)
    {
    }
}

// A constant buffer that holds a sequence is no sequence either, and a copy of what it holds
// is one.
void constantBufferOfSequence()
{
    for (x in gCountdown)
//CHECK:      ^^^^^^^^^^ the sequence of a 'for'-'in' loop does not conform to 'IEnumerable<T>'
//CHECK:      ^^^^^^^^^^ a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>', and type 'ConstantBuffer<Countdown
    {
    }

    Countdown countdown = gCountdown;
    for (x in countdown)
    {
    }
}

// The element type of the loop is the `T` of the conformance, so a type that conforms for two
// types `T` leaves the loop without one.
void twoElementTypes(IntsAndFloats sequence)
{
    for (x in sequence)
//CHECK:      ^^^^^^^^ the element type of a 'for'-'in' loop is ambiguous
//CHECK:      ^^^^^^^^ type 'IntsAndFloats' conforms to 'IEnumerable<int>' and to 'IEnumerable<float>'; a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>' for one type 'T'
    {
    }
}

void twoElementTypesOfGenericParameter<S>(S sequence)
    where S : IEnumerable<int>
    where S : IEnumerable<float>
{
    for (x in sequence)
//CHECK:      ^^^^^^^^ the element type of a 'for'-'in' loop is ambiguous
//CHECK:      ^^^^^^^^ type 'S' conforms to 'IEnumerable<int>' and to 'IEnumerable<float>'; a 'for'-'in' loop visits a sequence whose type conforms to 'IEnumerable<T>' for one type 'T'
    {
    }
}

void assignToLoopVariable(int values[2])
{
    for (x in values)
        x = 3;
//CHECK:  ^ left of '=' is not an l-value
//CHECK:  ^ left of '=' is not an l-value.
}

// The loop takes the name of its variable alone. The variable holds a copy of the element, so
// `var` would make an assignment to it look like one to the element.
void varLoopVariable(int values[2])
{
    for (var x in values)
//CHECK: ^^^ the variable of a 'for'-'in' loop cannot be declared with 'var'
//CHECK: ^^^ a 'for'-'in' loop takes the name of its variable alone, as in 'for (x in sequence)'; the variable is immutable and holds a copy of the element
    {
    }
}

void letLoopVariable(int values[2])
{
    for (let x in values)
//CHECK: ^^^ the variable of a 'for'-'in' loop cannot be declared with 'let'
//CHECK: ^^^ a 'for'-'in' loop takes the name of its variable alone, as in 'for (x in sequence)'; the variable is immutable and holds a copy of the element
    {
    }
}

void loopVariableAfterLoop(int values[2])
{
    for (x in values)
    {
    }
    int y = x;
//CHECK:    ^ undefined identifier
//CHECK:    ^ undefined identifier 'x'.
}

// An empty body gets no warning, as the empty body of an ordinary `for` loop gets none. The
// warning for an empty statement after an `if` does not apply, although the loop stands for
// a statement with an `if`.
void emptyBody(int values[2])
{
    for (x in values);
}
