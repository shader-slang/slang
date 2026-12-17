//TEST:SIMPLE(diag=CHECK):-experimental-feature
#language slang 202c

// The entry that a loop over a dictionary gives to its body is a copy of the key and the value,
// and it is read-only: a program changes the value of an entry by assigning to the dictionary
// at the key of the entry, which the first statement of the first loop does. Every other
// statement tries to write through an entry and is rejected.

import slang.collections;

void writeEntries(
    inout Dictionary<int, int> dictionary,
    inout Dictionary<int, ArrayList<int>> lists)
{
    for (entry in dictionary)
    {
        dictionary[entry.key] = entry.value + 1;

        entry.value = 1;
//CHECK:            ^ left of '=' is not an l-value
//CHECK:            ^ left of '=' is not an l-value.
        entry.key = 1;
//CHECK:          ^ left of '=' is not an l-value
//CHECK:          ^ left of '=' is not an l-value.
    }

    for (entry in lists)
    {
        entry.value.append(3);
//CHECK:                  ^ mutating method cannot be called on immutable value
//CHECK:                  ^ mutating method 'append' cannot be called on an immutable value
        entry.value[0] = 3;
//CHECK:               ^ left of '=' is not an l-value
//CHECK:               ^ left of '=' is not an l-value.
    }

    var cursor = dictionary.makeCursor();
    dictionary.readAndMoveNext(cursor).value.value = 1;
//CHECK:                                           ^ left of '=' is not an l-value
//CHECK:                                           ^ left of '=' is not an l-value.
}
