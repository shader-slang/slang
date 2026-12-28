//TEST:SIMPLE(filecheck=GLOBAL,exit-code=2): -no-codegen
//TEST:SIMPLE(filecheck=GLOBAL,exit-code=2): -no-codegen -DREQUIRED_FIRST
//TEST:SIMPLE(filecheck=READ,exit-code=2): -no-codegen -zero-initialize -DLOCAL
//TEST:SIMPLE(filecheck=READ,exit-code=2): -no-codegen -zero-initialize -DLOCAL -DREQUIRED_FIRST

// A required field prevents zero-initialization even if an earlier field
// visited the same class through Optional.
class Counter
{
    int value;
    __init(int n) { value = n; }
}

struct Mixed
{
#ifdef REQUIRED_FIRST
    Counter current;
    Optional<Counter> previous;
#else
    Optional<Counter> previous;
    Counter current;
#endif
}

#ifdef LOCAL
int readLocal()
{
    Mixed pair;
    return pair.current.value;
}
// READ: error[E41046]
// READ: variable 'pair.current'
#else
static Mixed pair;
// GLOBAL: error[E30045]
// GLOBAL: variable 'pair'
#endif
