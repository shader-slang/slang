//TEST:SIMPLE(diag=CHECK):-target host-cpp -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(diag=CAPABILITY):-target spirv -stage compute -entry computeMain -experimental-feature

// `__isUniquelyReferenced<T>` reads a reference count, so `T` has to be a counted reference
// type: a class, a COM interface, or an `Optional` of one. The front end accepts every `T`,
// because `T` can be a generic parameter of the calling code, as it is in `isUnique` below.
// Code generation reports the calls whose `T` is another type once the code is specialized.
// `Optional<int>` is a struct by then, so the message names that struct.
//
// Only host C++ code has counted references, so the function requires the capability
// `cpu_host_cpp`, and capability checking rejects an entry point of any other target that
// calls it, whatever `T` is.
//
// `tests/cpu-program/is-uniquely-referenced.slang` covers the accepted types.

import slang.collections;

//CAPABILITY: see definition of '__isUniquelyReferenced'
//CAPABILITY: see declaration of 'require'

struct Pair
{
    int first;
    int second;
}

bool isUnique<T>(inout T reference)
{
    return __isUniquelyReferenced(reference);
/*CHECK:
                                 ^ '__isUniquelyReferenced' requires a counted reference
                                 ^ '__isUniquelyReferenced' is applied to a value of type 'float', which is not a counted reference
*/
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CAPABILITY:
     ^^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^^ entrypoint 'computeMain' uses features that are not available in 'compute' stage
*/
{
    int number = 1;
    Pair pair = Pair(1, 2);
    Optional<int> optionalNumber = 3;
    float fraction = 0.5;

    int result = 0;
    if (__isUniquelyReferenced(number))
/*CHECK:
                              ^ '__isUniquelyReferenced' requires a counted reference
                              ^ '__isUniquelyReferenced' is applied to a value of type 'int', which is not a counted reference
*/
/*CAPABILITY:
        ^^^^^^^^^^^^^^^^^^^^^^ see using of '__isUniquelyReferenced'
*/
        result += 1;
    if (__isUniquelyReferenced(pair))
/*CHECK:
                              ^ '__isUniquelyReferenced' requires a counted reference
                              ^ '__isUniquelyReferenced' is applied to a value of type 'Pair', which is not a counted reference
*/
        result += 2;
    if (__isUniquelyReferenced(optionalNumber))
/*CHECK:
                              ^ '__isUniquelyReferenced' requires a counted reference
                              ^ '__isUniquelyReferenced' is applied to a value of type '_slang_Optional_int', which is not a counted reference
*/
        result += 4;
    if (isUnique(fraction))
        result += 8;
    outputBuffer[0] = result;
}
