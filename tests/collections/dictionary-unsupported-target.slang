//TEST:SIMPLE(diag=DICTIONARY):-target spirv -stage compute -entry lookUpMain -experimental-feature
//TEST:SIMPLE(diag=STRING):-target cpp -stage compute -entry hashMain -experimental-feature

// A dictionary requires the capability `cpu_host_cpp`, like a list, and so does the code that
// makes a string a key. Capability checking rejects an entry point of another target that uses
// either.

import slang.collections;

//DICTIONARY: see definition of 'operator[]'
//STRING: see definition of 'getHashCode'

RWStructuredBuffer<int> outputBuffer;

static Dictionary<int, int> gDictionary;

// This shader reads a dictionary through the subscript and calls no method of it.
[numthreads(1, 1, 1)]
void lookUpMain()
/*DICTIONARY:
     ^^^^^^^^^^ unavailable features in entry point
     ^^^^^^^^^^ entrypoint 'lookUpMain' uses features that are not available in 'compute' stage
*/
{
    outputBuffer[0] = gDictionary[1].value;
/*DICTIONARY:
                                 ^ see using of 'operator[]'
*/
}

// Kernel C++ code has the capability `cpp`, but it has no string values.
[numthreads(1, 1, 1)]
void hashMain()
/*STRING:
     ^^^^^^^^ unavailable features in entry point
     ^^^^^^^^ entrypoint 'hashMain' uses features that are not available in 'compute' stage
*/
{
    String key = "key";
    outputBuffer[0] = int(key.getHashCode());
/*STRING:
                              ^^^^^^^^^^^ see using of 'getHashCode'
*/
}
