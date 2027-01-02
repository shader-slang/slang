//TEST:EXECUTABLE(filecheck=CHECK):
//TEST:EXECUTABLE(filecheck=CHECK): -O2

// Checks functions that `throws` on both back ends that generate host code, when the value or
// the error is an object: the result of such a function holds the value and the error in a
// field of each type, so the value and the error can be class references and strings. Most
// cases create objects, on the path that returns and on the path that throws, and `main` prints
// the number of objects that are still alive at the end, which must be zero.
//
// `tests/cpu-program/throw-class-and-string.slang` checks the same rules together with a value
// that is a reference to a COM interface.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

// The error of the functions below whose error is plain data.
enum MakeError
{
    Negative,
    Missing,
}

// The class whose references the functions below return.
class Node
{
    int value;

    __init(int v)
    {
        value = v;
    }
}

// A value that holds a reference beside plain data, so that the result of a function has a
// reference in a field of a struct.
struct Holder
{
    Node node;
    int extra;
}

// An error that is an object, and that holds another object, its message.
class ErrorInfo
{
    int code;
    String message;

    __init(int c, String m)
    {
        code = c;
        message = m;
    }
}

// Returns a new node that holds `value`, and throws `Negative` when `value` is negative.
Node makeNode(int value) throws MakeError
{
    // The node is alive when the function throws, so the error path has to release it.
    let node = new Node(value);
    if (value < 0)
        throw MakeError.Negative;
    return node;
}

// Returns a new node that holds `value`, or `none` when `value` is zero, and throws `Negative`
// when `value` is negative.
Optional<Node> findNode(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    if (value == 0)
        return none;
    return new Node(value);
}

// Returns a holder of a new node that holds `value` and of `value + 1`, and throws `Negative`
// when `value` is negative.
Holder makeHolder(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    Holder holder = { new Node(value), value + 1 };
    return holder;
}

// Returns a string, and throws `Missing` when `value` is negative.
String makeName(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return "node";
}

// Returns a string literal as a `NativeString`, which is not an object, and throws `Missing`
// when `value` is negative.
NativeString makeNativeName(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return "native";
}

// Returns `value`, and throws an `ErrorInfo` with the code `-value` when `value` is negative.
int checkedValue(int value) throws ErrorInfo
{
    if (value < 0)
        throw new ErrorInfo(-value, "negative");
    return value;
}

// Throws an `ErrorInfo` with the code `-value` when `value` is negative. The function has no
// value to return, so its result holds only the error.
void checkValue(int value) throws ErrorInfo
{
    if (value < 0)
        throw new ErrorInfo(-value, "negative");
}

// Returns `value`, and throws a string when `value` is negative. The error is a string, which
// is an object as well.
int parsedValue(int value) throws String
{
    if (value < 0)
        throw "not a number";
    return value;
}

// Returns the sum of the values of two new nodes, and passes on the error of `makeNode` when
// `first` or `second` is negative. The first node is alive when the second call throws.
int sumOfNodes(int first, int second) throws MakeError
{
    let firstNode = try makeNode(first);
    let secondNode = try makeNode(second);
    return firstNode.value + secondNode.value;
}

void testNode(int value)
{
    do
    {
        let node = try makeNode(value);
        printf("node: %d\n", node.value);
    }
    catch (error: MakeError)
    {
        printf("node: error %d\n", int(error));
    }
}

void testOptionalNode(int value)
{
    do
    {
        if (let node = try findNode(value))
            printf("optional node: %d\n", node.value);
        else
            printf("optional node: none\n");
    }
    catch (error: MakeError)
    {
        printf("optional node: error %d\n", int(error));
    }
}

void testHolder(int value)
{
    do
    {
        let holder = try makeHolder(value);
        printf("holder: %d %d\n", holder.node.value, holder.extra);
    }
    catch (error: MakeError)
    {
        printf("holder: error %d\n", int(error));
    }
}

void testName(int value)
{
    do
    {
        let name = try makeName(value);
        printf("name: %d characters\n", name.getLength());
    }
    catch (error: MakeError)
    {
        printf("name: error %d\n", int(error));
    }
}

void testNativeName(int value)
{
    do
    {
        let name = try makeNativeName(value);
        printf("native name: %d characters\n", name.getLength());
    }
    catch (error: MakeError)
    {
        printf("native name: error %d\n", int(error));
    }
}

void testClassError(int value)
{
    do
    {
        let checked = try checkedValue(value);
        printf("class error: %d\n", checked);
    }
    catch (error: ErrorInfo)
    {
        printf("class error: code %d, %s\n", error.code, error.message);
    }
}

void testClassErrorOfVoidFunction(int value)
{
    do
    {
        try checkValue(value);
        printf("class error of void function: none\n");
    }
    catch (error: ErrorInfo)
    {
        printf("class error of void function: code %d\n", error.code);
    }
}

void testStringError(int value)
{
    do
    {
        let parsed = try parsedValue(value);
        printf("string error: %d\n", parsed);
    }
    catch (error: String)
    {
        printf("string error: %s (live %d)\n", error, int(liveObjectCount()));
    }
}

void testPropagation(int first, int second)
{
    do
    {
        let sum = try sumOfNodes(first, second);
        printf("propagation: %d\n", sum);
    }
    catch (error: MakeError)
    {
        printf("propagation: error %d\n", int(error));
    }
}

export __extern_cpp int main()
{
    // `main` returns 0, and the process ends with that value.
    // CHECK: result code = 0
    // CHECK: node: 3
    // CHECK-NEXT: node: error 0
    testNode(3);
    testNode(-3);
    // CHECK-NEXT: optional node: 4
    // CHECK-NEXT: optional node: none
    // CHECK-NEXT: optional node: error 0
    testOptionalNode(4);
    testOptionalNode(0);
    testOptionalNode(-4);
    // CHECK-NEXT: holder: 5 6
    // CHECK-NEXT: holder: error 0
    testHolder(5);
    testHolder(-5);
    // CHECK-NEXT: name: 4 characters
    // CHECK-NEXT: name: error 1
    testName(6);
    testName(-6);
    // CHECK-NEXT: native name: 6 characters
    // CHECK-NEXT: native name: error 1
    testNativeName(2);
    testNativeName(-2);
    // CHECK-NEXT: class error: 7
    // CHECK-NEXT: class error: code 7, negative
    testClassError(7);
    testClassError(-7);
    // CHECK-NEXT: class error of void function: none
    // CHECK-NEXT: class error of void function: code 8
    testClassErrorOfVoidFunction(8);
    testClassErrorOfVoidFunction(-8);
    // CHECK-NEXT: string error: 9
    // CHECK-NEXT: string error: not a number (live 1)
    testStringError(9);
    testStringError(-9);
    // CHECK-NEXT: propagation: 3
    // CHECK-NEXT: propagation: error 0
    testPropagation(1, 2);
    testPropagation(1, -2);
    // CHECK-NEXT: live objects: 0
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
