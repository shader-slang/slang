//TEST:LANG_SERVER(filecheck=CHECK):
#language slang 202c

// Checks that hover finds the loop variable, the sequence, and an expression in the body of a
// `for (x in sequence)` loop, both for a braced body and for a body that is a single statement.

int addOne(int value)
{
    return value + 1;
}

// The sum of `addOne` of each element of `values`, added twice: once by each of the loops.
int sumOf(int values[4])
{
    int total = 0;
//HOVER:18,10
//HOVER:18,18
    for (item in values)
    {
//HOVER:21,19
        total += addOne(item);
    }

    for (item in values)
//HOVER:26,25
        total += addOne(item);

    return total;
}

// CHECK: (local value) int item
// CHECK: (parameter) int[4] values
// CHECK: func addOne(int value) -> int
// CHECK: (local value) int item
