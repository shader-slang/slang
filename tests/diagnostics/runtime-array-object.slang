//TEST:SIMPLE(diag=ASSIGN):-target host-cpp -stage compute -entry computeMain -DREAD_BEFORE_ASSIGNMENT -experimental-feature
//TEST:SIMPLE(diag=DEFAULT):-target host-cpp -stage compute -entry computeMain -DDEFAULT_VALUE -experimental-feature

// `RuntimeArrayObject<T>` is a class, so the rules for class references apply to it: a variable
// of the type has to be assigned before it is read, and a value of the type has no default
// value. Each rule is checked by a compilation of its own, because the first error ends a
// compilation before the later checks run.
// `tests/cpu-program/runtime-array-object.slang` covers the accepted forms, and
// `runtime-array-object-unsupported-target.slang` the targets that cannot use the type.

import slang.collections;

#ifdef READ_BEFORE_ASSIGNMENT
int readBeforeAssignment()
{
    RuntimeArrayObject<int> array;
    return array.getCount();
/*ASSIGN:
                         ^ variable that holds a class reference is used before it is assigned
                         ^ variable 'array' holds a class reference and is used before it is assigned
*/
}
#else
int readBeforeAssignment()
{
    return 0;
}
#endif

// The check of a default value runs on the specialization, where the type is known.
T makeDefault<T>()
{
    T result = {};
/*DEFAULT:
               ^ a value that holds a class reference cannot be default-initialized
               ^ a value of type 'RuntimeArrayObject<int>' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
*/
    return result;
}

int useDefault()
{
#ifdef DEFAULT_VALUE
    let array = makeDefault<RuntimeArrayObject<int>>();
/*DEFAULT:
                                                    ^ see call to 'makeDefault'
*/
    return array.getCount() + makeDefault<int>();
#else
    return makeDefault<int>();
#endif
}

int accepted()
{
    RuntimeArrayObject<int> array;
    array = new RuntimeArrayObject<int>(2);
    Optional<RuntimeArrayObject<int>> spare = none;
    return array.getCount() + (spare.hasValue ? 1 : 0);
}

void computeMain()
{
    int result = readBeforeAssignment() + useDefault() + accepted();
/*DEFAULT:
                                                    ^ see call to 'useDefault'
*/
}
