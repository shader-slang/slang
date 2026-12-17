//TEST:LANG_SERVER(filecheck=CHECK):

// Checks that hover finds the loop variable, the sequence, and an expression in the body of a
// `for (x in sequence)` loop, both for a braced body and for a body that is a single statement.

int addOne(int value)
{
    return value + 1;
}

int sumOf(int values[4])
{
    int total = 0;
//HOVER:16,10
//HOVER:16,18
    for (item in values)
    {
//HOVER:19,19
        total += addOne(item);
    }

    for (item in values)
//HOVER:24,25
        total += addOne(item);

    return total;
}

// CHECK: (local value) int item
// CHECK: (parameter) int[4] values
// CHECK: func addOne(int value) -> int
// CHECK: (local value) int item
