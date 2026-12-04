//TEST:INTERPRET(hgvm):
//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// A call between host functions passes a closure like any other argument. The host cannot call
// `apply` or `applyGeneric`, so an empty closure leaves no type or constructor in the program,
// while a capturing closure keeps its type and initializes its captured field.
[host]
int apply<T : IFunc<int, int>>(T transform, int value)
{
    return transform(value);
}

[host]
int applyGeneric<T>(int value)
{
    return apply((int x) => x + 1, value);
}

void check(int actual, int expected)
{
    if (actual != expected)
    {
        let message = "Incorrect closure result";
        hgbc_asm { OpFail $message; };
    }
}

[host]
void main()
{
    check(apply((int x) => x + 1, 41), 42);
    check(applyGeneric<float>(41), 42);

    // Nonempty closures must still initialize and retain their captured fields.
    int offset = 7;
    check(apply((int x) => x + offset, 35), 42);
}

// CHECK: Section("TYPE")
// CHECK: = OpStructType [[OFFSET:%[A-Za-z0-9_]+]] {{%[A-Za-z0-9_]+}}
// CHECK-NOT: = OpStructType
// CHECK: Section("FUNC")
// CHECK: OpFieldAddress {{%[A-Za-z0-9_]+}} [[OFFSET]]
