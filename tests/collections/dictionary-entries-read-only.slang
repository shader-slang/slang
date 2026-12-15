//TEST:SIMPLE(diag=CHECK):-experimental-feature

// `keys[i]` and `values[i]` of a dictionary are read-only, and so are `keys` and `values` as a
// whole: a program changes the value of an entry by assigning to the dictionary at the key of
// the entry, which the first statement does. Every other statement tries to write through
// `keys` or `values` and is rejected.

import slang.collections;

void writeEntries(
    inout Dictionary<int, int> dictionary,
    inout Dictionary<int, ArrayList<int>> lists,
    Dictionary<int, int> other)
{
    dictionary[dictionary.keys[0]] = dictionary.values[0] + 1;

    dictionary.values[0] = 1;
//CHECK:                 ^ left of '=' is not an l-value
//CHECK:                 ^ left of '=' is not an l-value.
    dictionary.keys[0] = 1;
//CHECK:               ^ left of '=' is not an l-value
//CHECK:               ^ left of '=' is not an l-value.
    dictionary.values = other.values;
//CHECK:              ^ left of '=' is not an l-value
//CHECK:              ^ left of '=' is not an l-value.
    dictionary.keys = other.keys;
//CHECK:            ^ left of '=' is not an l-value
//CHECK:            ^ left of '=' is not an l-value.
    lists.values[0].append(3);
//CHECK:                  ^ mutating method cannot be called on immutable value
//CHECK:                  ^ mutating method 'append' cannot be called on an immutable value
    lists.values[0][0] = 3;
//CHECK:               ^ left of '=' is not an l-value
//CHECK:               ^ left of '=' is not an l-value.
}
