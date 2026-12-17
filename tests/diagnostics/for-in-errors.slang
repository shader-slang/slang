//TEST:SIMPLE(diag=CHECK):-target cpp -std 202c

// Checks the errors of the loop `for (x in sequence)`. The loop stands for a call of
// `makeCursor` and calls of `readAndMoveNext` on the sequence, so a sequence without them is
// reported as a missing member at the end of the loop header, once for each of the two.

// A type that has `makeCursor` and no `readAndMoveNext`.
struct NoRead
{
    int makeCursor() { return 0; }
}

void notEnumerable()
{
    for (x in 5)
//CHECK:       ^ member not found
//CHECK:       ^ 'makeCursor' is not a member of 'int'.
//CHECK:       ^ member not found
//CHECK:       ^ 'readAndMoveNext' is not a member of 'int'.
    {
    }
}

void sequenceWithoutRead()
{
    for (x in NoRead())
//CHECK:              ^ member not found
//CHECK:              ^ 'readAndMoveNext' is not a member of 'NoRead'.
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

void assignToLetLoopVariable(int values[2])
{
    for (let x in values)
        x = 3;
//CHECK:  ^ left of '=' is not an l-value
//CHECK:  ^ left of '=' is not an l-value.
}

// The loop variable holds a copy of the element, so the loop does not accept `var`: an
// assignment to the variable would look like one to the element.
void varLoopVariable(int values[2])
{
    for (var x in values)
//CHECK: ^^^ the variable of a 'for'-'in' loop cannot be declared with 'var'
//CHECK: ^^^ the variable of a 'for'-'in' loop is immutable and holds a copy of the element; declare it with 'let' or without a keyword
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
