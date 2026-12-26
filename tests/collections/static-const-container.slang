//TEST:SIMPLE(diag=KNOWN):-target host-cpp -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=SPECIALIZED):-target host-cpp -stage compute -entry computeMain -experimental-feature -DSPECIALIZED

// A container holds a reference to an array that is allocated when the program runs, so a
// container cannot be the value of a `static const` variable, which is a constant. Semantic
// checking reports a type that it can see contains a container. A type that contains one only
// for the type arguments in use is reported for the specialized code, which is a compilation
// of its own here, because the errors of semantic checking end a compilation before that
// check runs.

import slang.collections;

struct Table
{
    int id;
    ArrayList<float> weights;
}

// A variable that is `static` without `const` is storage, which the program fills in.
static ArrayList<int> gShared = ArrayList<int>();

#ifndef SPECIALIZED

static const ArrayList<int> gPrimes = ArrayList<int>();
//KNOWN:                    ^^^^^^^ a static const variable cannot hold a class reference
//KNOWN:                    ^^^^^^^ static const variable 'gPrimes' of type 'ArrayList<int>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const Table gTable = Table(1, ArrayList<float>());
//KNOWN:           ^^^^^^ a static const variable cannot hold a class reference
//KNOWN:           ^^^^^^ static const variable 'gTable' of type 'Table' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const Optional<ArrayList<int>> gSpare = none;
//KNOWN:                              ^^^^^^ a static const variable cannot hold a class reference
//KNOWN:                              ^^^^^^ static const variable 'gSpare' of type 'Optional<ArrayList<int>>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

static const Dictionary<int, float> gSquares = Dictionary<int, float>();
//KNOWN:                            ^^^^^^^^ a static const variable cannot hold a class reference
//KNOWN:                            ^^^^^^^^ static const variable 'gSquares' of type 'Dictionary<int, float>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'

int readLocal()
{
    static const ArrayList<int> local = ArrayList<int>();
//KNOWN:                        ^^^^^ a static const variable cannot hold a class reference
//KNOWN:                        ^^^^^ static const variable 'local' of type 'ArrayList<int>' holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
    return local.count;
}

void computeMain()
{
    gShared.append(gPrimes.count + gTable.id + gSquares.count + readLocal());
    if (let spare = gSpare)
        gShared.append(spare.count);
}

#else

interface IMake
{
    static This make();
    int getSize();
}

extension<T> ArrayList<T> : IMake
{
    static This make() { return ArrayList<T>(); }
    int getSize() { return count; }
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
    int getSize() { return value; }
}

struct Registry<T : IMake>
{
    static const T first = T.make();
/*SPECIALIZED:
                                 ^ a static const variable cannot hold a class reference
                                 ^ the value of a static const variable has type 'ArrayList' here, which holds a class reference; an object is created when the program runs, so it cannot be the value of a constant. Declare the variable 'static' without 'const'
*/
}

void computeMain()
{
    // `Plain` holds no container, so the constant of this specialization is accepted.
    gShared.append(Registry<Plain>.first.getSize());

    gShared.append(Registry<ArrayList<int>>.first.getSize());
}

#endif
