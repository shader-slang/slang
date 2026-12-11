//TEST:EXECUTABLE:

// The result of a function that `throws` holds the value and the error in a field of each type,
// so the value and the error can be class references, COM references and strings. Most cases
// create class instances, on the path that returns and on the path that throws, and `main`
// prints the number of instances that are still alive at the end, which must be zero.

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

enum MakeError
{
    Negative,
    Missing,
}

// `printf` currently drops an argument that a `catch` block computes from the caught error
// without a call, so the handlers below read the error through this function.
int codeOf(MakeError error)
{
    return int(error);
}

class Node
{
    int value;

    __init(int v)
    {
        value = v;
    }
}

struct Holder
{
    Node node;
    int extra;
}

class ErrorInfo
{
    int code;

    __init(int c)
    {
        code = c;
    }
}

[COM("3E0C1B5A-7D42-4F6E-9A18-5B2C7D9E0F31")]
interface ICounter
{
    int getValue();
}

class Counter : ICounter
{
    int value;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }
}

Node makeNode(int value) throws MakeError
{
    // The node is alive when the function throws, so the error path has to release it.
    let node = new Node(value);
    if (value < 0)
        throw MakeError.Negative;
    return node;
}

Optional<Node> findNode(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    if (value == 0)
        return none;
    return new Node(value);
}

Holder makeHolder(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    Holder holder = { new Node(value), value + 1 };
    return holder;
}

ICounter makeCounter(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    return new Counter(value);
}

String makeName(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return "node";
}

NativeString makeNativeName(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Missing;
    return "native";
}

// A null pointer is a value that the function returns, not an error.
Ptr<int> findSlot(int value) throws MakeError
{
    if (value < 0)
        throw MakeError.Negative;
    return nullptr;
}

int checkedValue(int value) throws ErrorInfo
{
    if (value < 0)
        throw new ErrorInfo(-value);
    return value;
}

void checkValue(int value) throws ErrorInfo
{
    if (value < 0)
        throw new ErrorInfo(-value);
}

// The first node is alive when the second call throws.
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
        printf("node: error %d\n", codeOf(error));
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
        printf("optional node: error %d\n", codeOf(error));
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
        printf("holder: error %d\n", codeOf(error));
    }
}

void testComReference(int value)
{
    do
    {
        let counter = try makeCounter(value);
        printf("COM reference: %d\n", counter.getValue());
    }
    catch (error: MakeError)
    {
        printf("COM reference: error %d\n", codeOf(error));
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
        printf("name: error %d\n", codeOf(error));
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
        printf("native name: error %d\n", codeOf(error));
    }
}

void testNullPointer(int value)
{
    do
    {
        let slot = try findSlot(value);
        printf("null pointer: %d\n", int(slot == nullptr));
    }
    catch (error: MakeError)
    {
        printf("null pointer: error %d\n", codeOf(error));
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
        printf("class error: code %d\n", error.code);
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

void testPropagation(int first, int second)
{
    do
    {
        let sum = try sumOfNodes(first, second);
        printf("propagation: %d\n", sum);
    }
    catch (error: MakeError)
    {
        printf("propagation: error %d\n", codeOf(error));
    }
}

export __extern_cpp int main()
{
    testNode(3);
    testNode(-3);
    testOptionalNode(4);
    testOptionalNode(0);
    testOptionalNode(-4);
    testHolder(5);
    testHolder(-5);
    testComReference(9);
    testComReference(-9);
    testName(6);
    testName(-6);
    testNativeName(2);
    testNativeName(-2);
    testNullPointer(1);
    testNullPointer(-1);
    testClassError(7);
    testClassError(-7);
    testClassErrorOfVoidFunction(8);
    testClassErrorOfVoidFunction(-8);
    testPropagation(1, 2);
    testPropagation(1, -2);
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
