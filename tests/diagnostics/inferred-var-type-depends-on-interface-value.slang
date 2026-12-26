// The type that is inferred for a variable can depend on the concrete type of a value of an
// interface type: `getMaker().make(1)` has the associated type `Product` of the concrete type of
// the value that `getMaker()` returns. Only a non-static local variable can have such a type.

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
    Ref<Product> shared();
}

// The file that `FileMaker.shared` refers to.
static File gSharedFile;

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

    Ref<File> shared() { return gSharedFile; }
}

IMaker getMaker()
{
    FileMaker maker;
    return maker;
}

// The interface-typed value is the result of a call, which the checker moves into a temporary.
static let gProduct = getMaker().make(1);
//CHECK:   ^^^^^^^^ E30626
//CHECK:   ^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

// The associated type is an argument of the inferred type.
static var gFound = getMaker().find(2);
//CHECK:   ^^^^^^ E30626
//CHECK:   ^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

// The initial value opens a reference to the associated type.
static let gShared = getMaker().shared();
//CHECK:   ^^^^^^^ E30626
//CHECK:   ^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

// The interface-typed value is a global variable.
static let gMaker = getMaker();
static let gProductOfGlobal = gMaker.make(3);
//CHECK:   ^^^^^^^^^^^^^^^^ E30626
//CHECK:   ^^^^^^^^^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

// The type of this variable is `int`, which does not depend on the value of `getMaker()`.
static let gId = getMaker().make(4).getId();

// An explicit type does not depend on the value of `getMaker()`.
static IHandle gHandle = getMaker().make(5);

struct Holder
{
    let product = getMaker().make(6);
//CHECK:^^^^^^^ E30626
//CHECK:^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'
}

int useStatic(IMaker makerParam)
{
    static let sProduct = getMaker().make(7);
//CHECK:       ^^^^^^^^ E30626
//CHECK:       ^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // The interface-typed value is a parameter.
    static let sProductOfParam = makerParam.make(8);
//CHECK:       ^^^^^^^^^^^^^^^ E30626
//CHECK:       ^^^^^^^^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    // The interface-typed value is a local variable.
    let localMaker = getMaker();
    static var sProductOfLocal = localMaker.make(9);
//CHECK:       ^^^^^^^^^^^^^^^ E30626
//CHECK:       ^^^^^^^^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    static let sId = getMaker().make(10).getId();

    // A non-static local variable can have such a type.
    let product = getMaker().make(11);
    var found = getMaker().find(12);
    let productOfLocal = localMaker.make(13);

    // The initial value has such a type through a type alias.
    typealias LocalProduct = localMaker.Product;
    LocalProduct productOfAlias = localMaker.make(14);
    static var sProductOfAlias = productOfAlias;
//CHECK:       ^^^^^^^^^^^^^^^ E30626
//CHECK:       ^^^^^^^^^^^^^^^ the type depends on the concrete type of a value of type 'IMaker'

    return sProduct.getId() + sProductOfParam.getId() + sProductOfLocal.getId() + sId +
           product.getId() + productOfLocal.getId() + sProductOfAlias.getId();
}

int useStaticOfGeneric<T : IMaker>(T maker)
{
    // The type `T.Product` depends on a generic parameter, not on a value.
    static let sProduct = maker.make(15);
    return sProduct.getId();
}

struct Wide<A, B, C, D, E, F, G, H>
{
}

Wide<T, T, T, T, T, T, T, T> widen<T>(T value)
{
    Wide<T, T, T, T, T, T, T, T> wide;
    return wide;
}

int useStaticOfWideType()
{
    // The type of `sWide` nests `Wide` 13 times, and each `Wide` refers to the type inside it
    // through 8 arguments, so the type refers to `int` along 8^13 paths. The checker visits
    // each of these types only once when it looks for a value of an interface type.
    static let sWide =
        widen(widen(widen(widen(widen(widen(widen(widen(widen(widen(widen(widen(widen(16)))))))))))));
    return 0;
}
