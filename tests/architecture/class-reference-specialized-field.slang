//TEST:SIMPLE(filecheck=PATH): -no-codegen -validate-ir -dump-ir
//TEST:SIMPLE(filecheck=READ,exit-code=2): -target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=READ,exit-code=2): -target host-cpp -stage compute -entry computeMain -DOPTIONAL
//TEST:SIMPLE(filecheck=RIGHT,exit-code=2): -target host-cpp -stage compute -entry computeMain -DOUTPUT
//TEST:SIMPLE(filecheck=LEFT,exit-code=2): -target host-cpp -stage compute -entry computeMain -DOUTPUT -DREVERSE

// Both boxes use the same key for item. Resolving a deferred check needs
// the field type in the particular specialization that contains it.
// A Counter field needs an initialized class reference.
class Counter
{
    int value;
    __init(int n) { value = n; }
}

// The same item declaration can hold a scalar in one box and a reference in another.
struct Box<T> { T item; }

#ifdef OUTPUT
void fill<A, B>(out Box<A> left, out Box<B> right) {}

// Only the class box should produce E41042. Check the name and the number
// of errors because the compiler can also warn about the scalar box.
// LEFT: error[E41042]
// LEFT-NOT: error[E41042]
// LEFT: out parameter 'left.item'
// LEFT-NOT: error[E41042]
// RIGHT: error[E41042]
// RIGHT-NOT: error[E41042]
// RIGHT: out parameter 'right.item'
// RIGHT-NOT: error[E41042]

#else
// Each path must use the item type of its own specialized box.
struct Pair<A, B>
{
    Box<A> first;
    Box<B> second;
}

Pair<A, B> make<A, B>()
{
    Pair<A, B> pair;
    return pair;
}

// PATH: {{^}}### LOWER-TO-IR:
// PATH-LABEL: {{^[ \t]*}}func %make
// PATH-DAG: {{^[ \t]*}}DeferredClassReferenceCheck({{.*}}"pair", {{.*}}%first, %item)
// PATH-DAG: {{^[ \t]*}}DeferredClassReferenceCheck({{.*}}"pair", {{.*}}%second, %item)
// PATH: {{^[ \t]*}}return_val(

// READ: error[E41046]
// READ: variable 'pair.second.item'
#endif

[numthreads(1,1,1)]
void computeMain()
{
#ifdef OUTPUT
#ifdef REVERSE
    Box<Counter> left;
    Box<int> right;
    fill<Counter, int>(left, right);
#else
    Box<int> left;
    Box<Counter> right;
    fill<int, Counter>(left, right);
#endif
#elif defined(OPTIONAL)
    let pair = make<int, Optional<Counter>>();
#else
    let pair = make<int, Counter>();
#endif
}
