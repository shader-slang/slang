//TEST:INTERPRET(filecheck=CHECK):

Optional<Optional<int>> getNone() { return none; }

void main()
{
    Optional<Optional<Optional<int>>> val = Optional<Optional<int>>(5);
    Optional<Optional<Optional<int>>> defaultVal1 = none;
    Optional<Optional<Optional<int>>> defaultVal2 = getNone();

    // Each level of nesting adds a `bool` to the 8 bytes of an `Optional<int>`.
    // CHECK: 16
    printf("%d\n", sizeof(val));

    // `getNone()` returns a value of the value type of `defaultVal2`, so `defaultVal2` holds
    // that value, `some(none)`, while `defaultVal1` is `none`.
    // CHECK: 0 1
    printf("%d %d\n", int(defaultVal1.hasValue), int(defaultVal2.hasValue));

    // CHECK: value: 5
    if (let x = val)
    {
        if (let y = x)
        {
            if (let z = y)
            {
                printf("value: %d\n", z);
            }
        }
    }
}