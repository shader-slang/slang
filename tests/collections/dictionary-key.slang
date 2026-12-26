//TEST:SIMPLE(diag=CHECK):-experimental-feature

// The key type of a dictionary has to conform to `IHashable`. A struct of the program does so
// by listing the interface, and the compiler provides the two methods; without the conformance
// the dictionary type is rejected.

import slang.collections;

struct Point
{
    int x;
    int y;
}

struct HashablePoint : IHashable
{
    int x;
    int y;
}

int accepted(Dictionary<HashablePoint, int> dictionary, HashablePoint point)
{
    return dictionary[point].value;
}

int rejected(Dictionary<Point, int> dictionary, Point point)
//CHECK:     ^^^^^^^^^^ type argument doesn't conform to interface
//CHECK:     ^^^^^^^^^^ type argument 'Point' does not conform to the required interface '__IHashable'
{
    return dictionary[point].value;
}
