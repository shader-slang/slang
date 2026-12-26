// A type can depend on the concrete type of a value of an interface type: `maker.Product` is the
// associated type `Product` of the concrete type of the value in `maker`. A non-static local
// variable can have such a type, also when the type is written in its declaration.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF):-output-using-type

interface IHandle
{
    int getId();
}

struct File : IHandle
{
    int id;
    int getId() { return id; }
}

interface IMaker
{
    associatedtype Product : IHandle;
    Product make(int id);
    Optional<Product> find(int id);
}

struct FileMaker : IMaker
{
    typealias Product = File;

    File make(int id)
    {
        File file;
        file.id = id;
        return file;
    }

    Optional<File> find(int id)
    {
        if (id < 0)
            return none;
        return make(id);
    }
}

IMaker getMaker()
{
    FileMaker maker;
    return maker;
}

struct Box<T>
{
    T value;
}

int getIdOf<T : IHandle>(T handle)
{
    return handle.getId();
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let maker = getMaker();

    // The type is written as a member of the value.
    // BUF: 1
    maker.Product a = maker.make(1);
    outputBuffer[0] = a.getId();

    // The type is written as an alias of such a type.
    // BUF-NEXT: 2
    typealias LocalProduct = maker.Product;
    LocalProduct b = maker.make(2);
    outputBuffer[1] = b.getId();

    // The type is inferred from a variable whose type is written.
    // BUF-NEXT: 3
    var c = b;
    c = maker.make(3);
    outputBuffer[2] = getIdOf(c);

    // The associated type is an argument of the written type.
    // BUF-NEXT: 4
    Optional<LocalProduct> d = maker.find(4);
    if (let found = d)
        outputBuffer[3] = found.getId();

    // BUF-NEXT: 5
    Box<maker.Product> box;
    box.value = maker.make(5);
    outputBuffer[4] = box.value.getId();

    // The variable is declared in a `for` statement.
    // BUF-NEXT: 6
    for (maker.Product e = maker.make(6); outputBuffer[5] == 0;)
        outputBuffer[5] = e.getId();

    // The variable is declared in a nested block.
    // BUF-NEXT: 7
    {
        LocalProduct f = maker.make(7);
        outputBuffer[6] = f.getId();
    }

    // The variable is assigned a value of the same type.
    // BUF-NEXT: 8
    maker.Product g = a;
    g = maker.make(8);
    outputBuffer[7] = g.getId();

    // A lambda expression uses the value through a variable whose type does not depend on it.
    // BUF-NEXT: 19
    let idOfG = g.getId();
    let addIdOfG = (int x) => idOfG + x;
    outputBuffer[8] = addIdOfG(11);

    // A local variable in the body of a lambda expression has such a type, where the body
    // declares the value of the interface type itself.
    // BUF-NEXT: 29
    let makeAndGetId = (int id) =>
    {
        let localMaker = getMaker();
        localMaker.Product made = localMaker.make(id);
        return made.getId() + 20;
    };
    outputBuffer[9] = makeAndGetId(9);
}
