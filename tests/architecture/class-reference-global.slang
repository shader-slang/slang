//TEST:SIMPLE(filecheck=REQUIRED,exit-code=2): -no-codegen -DDIRECT
//TEST:SIMPLE(filecheck=REQUIRED,exit-code=2): -no-codegen
//TEST:SIMPLE(filecheck=OPTIONAL,exit-code=2): -no-codegen -DMAYBE
//TEST:SIMPLE: -no-codegen -DSCALAR

// Semantic checking needs the class-reference kind of the whole global.
// For an out parameter, lowering can recover the same field information
// independently (see class-out-field.slang).
class Counter
{
    int value;
    __init(int n) { value = n; }
}

struct Direct { Counter item; }
struct Box<T> { T item; }

#if defined(DIRECT)
static Direct data;
#elif defined(SCALAR)
static Box<int> data;
#elif defined(MAYBE)
static Box<Optional<Counter>> data;
#else
static Box<Counter> data;
#endif

// REQUIRED: error[E30045]
// REQUIRED: variable 'data'
// OPTIONAL: error[E30044]
// OPTIONAL: variable 'data'
