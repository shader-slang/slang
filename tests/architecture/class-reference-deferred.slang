//TEST:SIMPLE(filecheck=DEFER): -no-codegen -validate-ir -dump-ir
//TEST:SIMPLE(filecheck=SECOND,exit-code=2): -target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=FIRST,exit-code=2): -target host-cpp -stage compute -entry computeMain -DREVERSE
//TEST:SIMPLE(filecheck=FIRST,exit-code=2): -target host-cpp -stage compute -entry computeMain -DBOTH
//TEST:SIMPLE(filecheck=PLAIN_CASE): -target host-cpp -stage compute -entry computeMain -DPLAIN
//TEST:SIMPLE(filecheck=OUT,exit-code=2): -target host-cpp -stage compute -entry computeMain -DOUTPUT

// In Pair<int, Counter>, specialization rules out the first field. Keep a
// deferred check for each field even though the return can produce only
// one diagnostic.
// A Counter field needs an initialized class reference.
class Counter
{
    int value;
    __init(int n) { value = n; }
}

// Each field can independently acquire a reference type during specialization.
struct Pair<A, B>
{
    A first;
    B second;
}

#ifdef OUTPUT
void fill<A, B>(out Pair<A, B> pair) {}

// OUT: error[E41042]
// OUT: out parameter 'pair.second'

#else
Pair<A, B> make<A, B>()
{
    Pair<A, B> pair;
    return pair;
}

// DEFER: {{^}}### LOWER-TO-IR:
// DEFER-LABEL: {{^[ \t]*}}func %make
// DEFER-DAG: {{^[ \t]*}}DeferredClassReferenceCheck({{.*}}"pair", {{.*}}%first)
// DEFER-DAG: {{^[ \t]*}}DeferredClassReferenceCheck({{.*}}"pair", {{.*}}%second)
// DEFER: {{^[ \t]*}}return_val(

// SECOND: error[E41046]
// SECOND: variable 'pair.second'

// When both fields hold references, report the first one just once.
// FIRST: error[E41046]
// FIRST: variable 'pair.first'
// FIRST-NOT: error[E41046]

// PLAIN_CASE: void computeMain(
#endif

[numthreads(1,1,1)]
void computeMain()
{
#if defined(OUTPUT)
    Pair<int, Counter> pair;
    fill<int, Counter>(pair);
#elif defined(REVERSE)
    let pair = make<Counter, int>();
#elif defined(BOTH)
    let pair = make<Counter, Counter>();
#elif defined(PLAIN)
    let pair = make<int, int>();
#else
    let pair = make<int, Counter>();
#endif
}
