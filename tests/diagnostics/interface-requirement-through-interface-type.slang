//TEST:SIMPLE(diag=CHECK): -target spirv

// An interface type has no witness table, so a value requirement of an interface cannot be
// referenced through the interface type itself. Conforming types and constrained generic type
// parameters supply the witness and remain valid.

// Interface declaring the static value requirements accessed through the interface type.
interface ILog
{
    static void reset(int value);
    static const int kLevel;
    static int add(int a, int b);
    static int withDefault() { return 1; }
}

// Concrete implementation satisfying ILog's static requirements.
struct LogImpl : ILog
{
    static void reset(int value) {}
    static const int kLevel = 3;
    static int add(int a, int b) { return a + b; }
}

int callThroughGeneric<T : ILog>(int value)
{
    T.reset(value);
    return T.add(value, T.kLevel);
}

int callThroughConcrete(int value)
{
    LogImpl.reset(value);
    return LogImpl.add(value, LogImpl.kLevel) + LogImpl.withDefault();
}

int useValidAccesses(int value)
{
    return callThroughGeneric<LogImpl>(value) + callThroughConcrete(value);
}

// Derived interface inheriting the static value requirements from ILog.
interface IDerivedLog : ILog
{
}

int directDerivedCall()
{
    return IDerivedLog.add(1, 2);
//CHECK:               ^^^ cannot access interface requirement through interface type
//CHECK:               ^^^ type 'IDerivedLog' cannot be used to refer to interface requirement 'add'; access it through a conforming type or a generic type parameter constrained to the interface
}

int directCall()
{
    ILog.reset(2);
//CHECK: ^^^^^ cannot access interface requirement through interface type
//CHECK: ^^^^^ type 'ILog' cannot be used to refer to interface requirement 'reset'; access it through a conforming type or a generic type parameter constrained to the interface
    return 0;
}

int directConst()
{
    return ILog.kLevel;
//CHECK:        ^^^^^^ cannot access interface requirement through interface type
//CHECK:        ^^^^^^ type 'ILog' cannot be used to refer to interface requirement 'kLevel'; access it through a conforming type or a generic type parameter constrained to the interface
}

int directDefaultCall()
{
    return ILog.withDefault();
//CHECK:        ^^^^^^^^^^^ cannot access interface requirement through interface type
//CHECK:        ^^^^^^^^^^^ type 'ILog' cannot be used to refer to interface requirement 'withDefault'; access it through a conforming type or a generic type parameter constrained to the interface
}
