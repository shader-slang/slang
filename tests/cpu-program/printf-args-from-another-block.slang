//TEST:EXECUTABLE(targets=cpu+llvm):
//TEST:INTERPRET(filecheck=CHECK):

// An argument of `printf` reaches the generated code when its value is computed in a basic block
// other than the one that prints it, and when it is a part of a larger value.

// The error of `make`. The test throws `Missing`, whose value is 1, so the value that a handler
// prints differs from a zero-initialized argument.
enum MakeError
{
    Negative,
    Missing,
}

// Return `value`, or throw `MakeError.Missing` when `value` is negative.
int make(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return value;
}

// A value whose last field lies after two others, so reading that field in place takes its offset
// and its size.
struct Triple
{
    int first;
    int second;
    int third;
}

Triple makeTriple(int value)
{
    Triple triple = { value, value + 1, value + 2 };
    return triple;
}

int[3] makeArray(int value)
{
    int result[3] = { value, value + 1, value + 2 };
    return result;
}

// With a single `try`, the error is a value of the block that tests the result of the call, and
// the `catch` block prints it.
void testCatch(int value)
{
    do
    {
        let made = try make(value);
        printf("made %d\n", made);
    }
    catch (error: MakeError)
    {
        printf("error %d\n", int(error));
    }
}

// `a` is a value of the loop, and the block after the loop prints it.
void testLoop()
{
    int a = 0;
    int b = 0;
    int c = 0;

    for (int i = 0; i < 8; ++i)
        a++;

    printf("%d, %d, %d\n", a, b, c);
}

// The interpreter reads a field and an element in place, inside the value that a call returns.
void testProjection()
{
    let triple = makeTriple(1);
    printf("field %d\n", triple.third);

    let array = makeArray(4);
    printf("element %d\n", array[2]);
}

export __extern_cpp int main()
{
    testCatch(3);
    testCatch(-3);
    testLoop();
    testProjection();
    return 0;
}

// CHECK: made 3
// CHECK-NEXT: error 1
// CHECK-NEXT: 8, 0, 0
// CHECK-NEXT: field 3
// CHECK-NEXT: element 6
