// A lambda expression captures a variable of the enclosing function in a field of a struct, and
// its result type is the result type of a function of that struct. Neither type can depend on
// the concrete type of a value of an interface type.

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

int useLambdas()
{
    // The type of the captured variable is inferred.
    let product = getMaker().make(1);
    let addId = (int x) => product.getId() + x;
//CHECK:                   ^^^^^^^ E30627
//CHECK:                   ^^^^^^^ the type of 'product' depends on the concrete type of a value of type 'IMaker'

    // The lambda expression returns the captured variable. The checker reports the capture, and
    // not the result type that follows from it.
    let getProduct = () => product;
//CHECK:                   ^^^^^^^ E30627
//CHECK:                   ^^^^^^^ the type of 'product' depends on the concrete type of a value of type 'IMaker'

    // The associated type is an argument of the type of the captured variable.
    let found = getMaker().find(2);
    let hasFound = () => found.hasValue;
//CHECK:                 ^^^^^ E30627
//CHECK:                 ^^^^^ the type of 'found' depends on the concrete type of a value of type 'IMaker'

    // The type of the captured variable is written. The checker reports the first use of a
    // variable in a lambda expression only.
    let maker = getMaker();
    maker.Product productOfMaker = maker.make(3);
    let getIdOfMaker = () => productOfMaker.getId() + productOfMaker.getId();
//CHECK:                     ^^^^^^^^^^^^^^ E30627
//CHECK:                     ^^^^^^^^^^^^^^ the type of 'productOfMaker' depends on the concrete type of a value of type 'IMaker'

    // The type of the captured variable is written as an alias of such a type.
    typealias LocalProduct = maker.Product;
    LocalProduct productOfAlias = maker.make(5);
    let getIdOfAlias = () => productOfAlias.getId();
//CHECK:                     ^^^^^^^^^^^^^^ E30627
//CHECK:                     ^^^^^^^^^^^^^^ the type of 'productOfAlias' depends on the concrete type of a value of type 'IMaker'

    // The lambda expression that uses the variable is inside another one, which captures the
    // variable to pass it on.
    let other = getMaker().make(4);
    let outer = (int x) =>
//CHECK:                ^^ E30627
//CHECK:                ^^ the type of 'other' depends on the concrete type of a value of type 'IMaker'
    {
        let inner = (int y) => other.getId() + y;
//CHECK:                       ^^^^^ E30627
//CHECK:                       ^^^^^ the type of 'other' depends on the concrete type of a value of type 'IMaker'
        return inner(x);
    };

    // The result of the lambda expression has such a type.
    let makeProduct = (int id) => getMaker().make(id);
//CHECK:                       ^^ E30628
//CHECK:                       ^^ the result type depends on the concrete type of a value of type 'IMaker'

    // A lambda expression can capture a variable whose type does not depend on such a value.
    let id = product.getId();
    let addIdOfProduct = (int x) => id + x;
    IHandle handle = product;
    let getHandle = () => handle;

    return addId(1) + (hasFound() ? 1 : 0) + getIdOfMaker() + outer(1) + addIdOfProduct(1);
}
