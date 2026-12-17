//TEST:SIMPLE(diag=CHECK):-target cpp

// Checks the errors of the loop `for (x in sequence)`. The loop stands for a call of
// `makeIterator` on the sequence and calls of `next` on the iterator, so a sequence without
// them is reported as a missing member at the end of the loop header.

// A type that has `makeIterator`, whose result has no `next`: an `int` is not an iterator.
struct NoNext
{
    int makeIterator() { return 0; }
}

void notEnumerable()
{
    for (x in 5)
//CHECK:       ^ member not found
//CHECK:       ^ 'makeIterator' is not a member of 'int'.
    {
    }
}

void iteratorWithoutNext()
{
    for (x in NoNext())
//CHECK:              ^ member not found
//CHECK:              ^ 'next' is not a member of 'int'.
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
