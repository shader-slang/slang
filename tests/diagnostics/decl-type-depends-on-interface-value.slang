// A type can depend on the concrete type of a value of an interface type: `maker.Product` is the
// associated type `Product` of the concrete type of the value in `maker`. Only a non-static local
// variable can have such a type, also when the type is written in the declaration.

//TEST:SIMPLE(diag=CHECK):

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

    Optional<File> find(int id) { return make(id); }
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

static let gMaker = getMaker();

// A global variable.
static gMaker.Product gProduct = gMaker.make(1);
//CHECK:              ^^^^^^^^ E30626
//CHECK:              ^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

// The associated type is an argument of the written type.
static Box<gMaker.Product> gBox;
//CHECK:                   ^^^^ E30626
//CHECK:                   ^^^^ the type depends on the concrete type of a value of type 'IMaker'

struct Holder
{
    // A field. The parameter that the synthesized constructor of `Holder` has for the field
    // gets no diagnostic of its own.
    gMaker.Product product;
//CHECK:           ^^^^^^^ E30626
//CHECK:           ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // A static member.
    static gMaker.Product sProduct = gMaker.make(2);
//CHECK:                  ^^^^^^^^ E30626
//CHECK:                  ^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // A property.
    property gMaker.Product made
//CHECK:                    ^^^^ E30626
//CHECK:                    ^^^^ the type depends on the concrete type of a value of type 'IMaker'
    {
        get { return gMaker.make(3); }
    }

    // The result of a subscript.
    __subscript(int id) -> gMaker.Product
//CHECK:       ^ E30626
//CHECK:       ^ the type depends on the concrete type of a value of type 'IMaker'
    {
        get { return gMaker.make(id); }
    }
}

// A parameter.
int getIdOf(gMaker.Product product)
//CHECK:                   ^^^^^^^ E30626
//CHECK:                   ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'
{
    return product.getId();
}

// An `out` parameter.
void makeInto(out gMaker.Product product)
//CHECK:                         ^^^^^^^ E30626
//CHECK:                         ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'
{
    product = gMaker.make(4);
}

// The result of a function. The variable that is initialized with a call of the function gets
// no diagnostic of its own.
gMaker.Product makeOne()
//CHECK:       ^^^^^^^ E30626
//CHECK:       ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'
{
    return gMaker.make(5);
}
static let gMadeOne = makeOne();

int useLocals()
{
    let maker = getMaker();

    // A `static` local variable.
    static maker.Product sProduct = maker.make(6);
//CHECK:                 ^^^^^^^^ E30626
//CHECK:                 ^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // The written type is an alias of such a type.
    typealias LocalProduct = maker.Product;
    static LocalProduct sProductOfAlias = maker.make(7);
//CHECK:                ^^^^^^^^^^^^^^^ E30626
//CHECK:                ^^^^^^^^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // A field of a struct that is declared in the function.
    struct LocalHolder
    {
        maker.Product product;
//CHECK:              ^^^^^^^ E30626
//CHECK:              ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'
    }

    // A parameter of a lambda expression.
    let getIdOfProduct = (maker.Product product) => product.getId();
//CHECK:                                ^^^^^^^ E30626
//CHECK:                                ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // A non-static local variable can have such a type.
    maker.Product product = maker.make(8);
    LocalProduct productOfAlias = maker.make(9);
    Optional<LocalProduct> found = maker.find(10);
    Box<maker.Product> box;
    box.value = product;
    for (maker.Product productOfLoop = maker.make(11); productOfLoop.getId() < 0;)
    {
        maker.Product productOfBlock = productOfLoop;
    }

    return sProduct.getId() + sProductOfAlias.getId() + product.getId() + productOfAlias.getId() +
           box.value.getId();
}
