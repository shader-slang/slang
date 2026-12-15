//TEST:SIMPLE(diag=CHECK):-experimental-feature

// The key type of a dictionary has to implement `IHashable`. A type of the program does so by
// declaring how two keys compare and what the hash code of a key is; without the declaration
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
    bool equals(HashablePoint other) { return x == other.x && y == other.y; }
    uint getHashCode() { return uint(x).getHashCode() * 31u + uint(y).getHashCode(); }
}

int accepted(Dictionary<HashablePoint, int> dictionary, HashablePoint point)
{
    return dictionary[point];
}

int rejected(Dictionary<Point, int> dictionary, Point point)
//CHECK:     ^^^^^^^^^^ type argument doesn't conform to interface
//CHECK:     ^^^^^^^^^^ type argument 'Point' does not conform to the required interface 'IHashable'
{
    return dictionary[point];
}

// A floating-point number is not a key, because `NaN` does not compare equal to itself.
int rejectedFloat(Dictionary<float, int> dictionary)
//CHECK:          ^^^^^^^^^^ type argument doesn't conform to interface
//CHECK:          ^^^^^^^^^^ type argument 'float' does not conform to the required interface 'IHashable'
{
    return dictionary[1.0f];
}
