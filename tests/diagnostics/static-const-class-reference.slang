//TEST:SIMPLE(diag=KNOWN):-target host-cpp -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=SPECIALIZED):-target host-cpp -stage compute -entry computeMain -experimental-feature -DSPECIALIZED

// A `static const` variable is a constant: its value is repeated at each use, and no code
// retains or releases what it holds. An object exists once and is created when the program
// runs, so a constant cannot hold a class reference, not even an optional one. Semantic
// checking reports a type that it can see holds a reference. A type that holds one only for
// the type arguments in use is reported for the specialized code, which is a compilation of its
// own here, because the errors of semantic checking end a compilation before that check runs.

import slang.collections;

interface IMake
{
    static This make();
    int get();
}

class Box : IMake
{
    int value;
    __init(int v) { value = v; }
    static Box make() { return new Box(7); }
    int get() { return value; }
}

struct Plain : IMake
{
    int value;
    static Plain make()
    {
        Plain plain;
        plain.value = 3;
        return plain;
    }
    int get() { return value; }
}

struct Holder
{
    int count;
    Box box;
}

struct Pair<T>
{
    T first;
    T second;
}

#ifndef SPECIALIZED

static const Box gBox = new Box(1);
//KNOWN:         ^^^^ a static const variable cannot hold a class reference
//KNOWN:         ^^^^ static const variable 'gBox' of type 'Box' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const RuntimeArrayObject<int> gTable = new RuntimeArrayObject<int>(3);
//KNOWN:                             ^^^^^^ a static const variable cannot hold a class reference
//KNOWN:                             ^^^^^^ static const variable 'gTable' of type 'RuntimeArrayObject<int>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const Optional<Box> gSpare = none;
//KNOWN:                   ^^^^^^ a static const variable cannot hold a class reference
//KNOWN:                   ^^^^^^ static const variable 'gSpare' of type 'Optional<Box>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const Holder gHolder = Holder(2, new Box(2));
//KNOWN:            ^^^^^^^ a static const variable cannot hold a class reference
//KNOWN:            ^^^^^^^ static const variable 'gHolder' of type 'Holder' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

// A variable that is `static` without `const` is storage, which owns the object, and a constant
// of a type without a reference stays a constant.
static Box gShared = new Box(5);
static const int gCount = 3;

int readLocal()
{
    static const Box box = new Box(9);
//KNOWN:             ^^^ a static const variable cannot hold a class reference
//KNOWN:             ^^^ static const variable 'box' of type 'Box' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
    return box.value;
}

// An array object is a reference whatever its element type is, so the type argument does not
// have to be known.
int countElements<T>(T value)
{
    static const RuntimeArrayObject<T> table = new RuntimeArrayObject<T>(2);
//KNOWN:                               ^^^^^ a static const variable cannot hold a class reference
//KNOWN:                               ^^^^^ static const variable 'table' of type 'RuntimeArrayObject<T>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
    return table.getCount();
}

void computeMain()
{
    int result = gBox.value + gTable.getCount() + gHolder.count + gShared.value + gCount +
                 readLocal() + countElements<int>(1);
    if (let spare = gSpare)
        result += spare.value;
}

#else

struct Registry<T : IMake>
{
    static const T first = T.make();
/*SPECIALIZED:
                                 ^ a static const variable cannot hold a class reference
                                 ^ the value of a static const variable has type 'Box' here, which holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
*/
}

int readLocal<T : IMake>()
{
    static const T value = T.make();
/*SPECIALIZED:
                                 ^ a static const variable cannot hold a class reference
                                 ^ the value of a static const variable has type 'Box' here, which holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
*/
    return value.get();
}

// The calls of `make` are parts of the pair, so the pair is reported, and once.
struct PairRegistry<T : IMake>
{
    static const Pair<T> both = Pair<T>(T.make(), T.make());
/*SPECIALIZED:
                                       ^ a static const variable cannot hold a class reference
                                       ^ the value of a static const variable has type 'Pair' here, which holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
*/
}

// The type of the variable is an interface, and its value is an object of a class.
static const IMake gMade = Box.make();
/*SPECIALIZED:
                                   ^ a static const variable cannot hold a class reference
                                   ^ the value of a static const variable has type 'Box' here, which holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
*/

void computeMain()
{
    // `Plain` holds no reference, so the constants of these specializations are accepted.
    int accepted = Registry<Plain>.first.get() + readLocal<Plain>() +
                   PairRegistry<Plain>.both.first.get();

    int result = accepted + Registry<Box>.first.get() + readLocal<Box>() +
                 PairRegistry<Box>.both.first.get() + gMade.get();
}

#endif
