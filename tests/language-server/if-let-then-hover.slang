//TEST:LANG_SERVER(filecheck=CHECK):

// Checks that hover finds an expression in the body of an `if (let ...)` statement, both
// for a braced body and for a body that is a single statement.

Optional<int> findValue(int key)
{
    if (key > 0)
        return key;
    return none;
}

int addOne(int value)
{
    return value + 1;
}

int addTwo(int value)
{
    return value + 2;
}

int lookUp(int key)
{
    int result = 0;
    if (let value = findValue(key))
    {
//HOVER:29,19
        result = addOne(value);
    }

    if (let value = findValue(key + 1))
//HOVER:34,19
        result = addTwo(value);

    return result;
}

// CHECK: func addOne(int value) -> int
// CHECK: func addTwo(int value) -> int
