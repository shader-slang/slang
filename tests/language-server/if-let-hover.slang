//TEST:LANG_SERVER(filecheck=CHECK):

// Checks that hover finds the expression that an `if (let ...)` statement tests, and an
// expression in its `else` branch.

Optional<int> findValue(int key)
{
    if (key > 0)
        return key;
    return none;
}

int fallbackValue()
{
    return 7;
}

int lookUp(int key)
{
//HOVER:21,23
    if (let value = findValue(key))
    {
        return value;
    }
    else
    {
//HOVER:28,18
        return fallbackValue();
    }
}

// CHECK: func findValue(int key) -> Optional<int>
// CHECK: func fallbackValue() -> int
