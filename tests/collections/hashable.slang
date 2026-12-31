//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks `IHashable` of the `collections` module: which values of the builtin types are
// identical, the methods that the compiler provides for a struct, the identity of objects, and
// the use of all of them as the keys of a dictionary and with `indexOf`. Each case prints `1`
// for a pair of values that are identical and `0` for a pair that are not, and reports a pair
// of identical values whose hash codes differ.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

void report<T : IHashable>(T a, T b)
{
    let identical = a.isIdenticalTo(b);
    if (identical != b.isIdenticalTo(a))
        printf(" (not symmetric)");
    if (identical && a.getHashCode() != b.getHashCode())
        printf(" (hash codes differ)");
    printf(" %d", int(identical));
}

// A `NaN` that the C++ compiler cannot fold into a constant.
[noinline]
float makeNaN(float zero)
{
    return zero / zero;
}

enum Color
{
    Red,
    Green,
    Blue,
}

enum Small : uint8_t
{
    A = 200,
    B = 201,
}

class Node
{
    int value;
    __init(int v) { value = v; }
}

// The compiler provides both methods from the fields.
struct Cell : IHashable
{
    int column;
    String name;
    float weight;

    // A static member is not a field of a value, and has no part in the methods.
    static int cellCount = 0;
}

// The conformance can also be declared in an extension.
struct Size
{
    int width;
    int height;
}

extension Size : IHashable
{
}

// The fields can be of a type parameter, of another struct, of a container, or of a class.
struct Pair<T : IHashable> : IHashable
{
    T first;
    T second;
}

struct Shape : IHashable
{
    Size size;
    Color color;
    ArrayList<int> points;
    Node owner;
}

struct Unit : IHashable
{
}

// A struct that declares both methods keeps them. This one ignores `note` in both.
struct Tagged : IHashable
{
    int id;
    int note;
    HashCode getHashCode() { return id.getHashCode(); }
    bool isIdenticalTo(Tagged other) { return id == other.id; }
}

// A struct that declares one method keeps it, and the compiler provides the other.
struct OnlyHash : IHashable
{
    int id;
    HashCode getHashCode() { return 7; }
}

struct OnlyIdentical : IHashable
{
    int id;

    // Counts the calls, so that the output shows that this method is the one that runs.
    static int comparisonCount = 0;
    bool isIdenticalTo(OnlyIdentical other)
    {
        comparisonCount++;
        return id == other.id;
    }
}

[noinline]
void testBuiltinTypes()
{
    printf("  int:");
    report(3, 3);
    report(3, 4);
    printf(", uint8:");
    report(uint8_t(200), uint8_t(200));
    report(uint8_t(200), uint8_t(201));
    printf(", int64:");
    report(int64_t(1) << 40, int64_t(1) << 40);
    report(int64_t(1) << 40, int64_t(1) << 41);
    printf(", bool:");
    report(true, true);
    report(true, false);
    printf("\n  float:");
    report(1.5f, 1.5f);
    report(1.5f, 2.5f);
    printf(", zeros:");
    report(0.0f, 0.0f);
    report(0.0f, -0.0f);
    printf(", nan:");
    let nan = makeNaN(0.0f);
    report(nan, nan);
    report(nan, 1.0f);
    printf(", double:");
    report(1.5lf, 1.5lf);
    report(0.0lf, -0.0lf);
    printf(", half:");
    report(half(1.5), half(1.5));
    report(half(1.5), half(2.5));
    printf("\n  enum:");
    report(Color.Green, Color.Green);
    report(Color.Green, Color.Blue);
    report(Small.B, Small.B);
    report(Small.A, Small.B);
    printf(", string:");
    report("abc", "abc");
    report("abc", "abd");
    report(String(NativeString("12")), "12");
    report("", "a");
    printf("\n");
}

[noinline]
void testCompositeTypes()
{
    printf("  vector:");
    report(int3(1, 2, 3), int3(1, 2, 3));
    report(int3(1, 2, 3), int3(1, 2, 4));
    report(float2(0, 1), float2(-0.0f, 1));
    report(bool2(true, false), bool2(true, false));
    printf(", matrix:");
    let m = float2x2(1, 2, 3, 4);
    let n = float2x2(1, 2, 3, 5);
    report(m, m);
    report(m, n);
    printf(", array:");
    int a[3] = { 1, 2, 3 };
    int b[3] = { 1, 2, 4 };
    report(a, a);
    report(a, b);
    printf(", tuple:");
    report(makeTuple(1, 2.0f, true), makeTuple(1, 2.0f, true));
    report(makeTuple(1, 2.0f, true), makeTuple(1, 2.0f, false));
    printf("\n  optional:");
    Optional<int> absent = none;
    Optional<int> five = 5;
    Optional<int> six = 6;
    report(absent, absent);
    report(five, five);
    report(five, six);
    report(absent, five);
    printf(", pointer:");
    int storage = 7;
    int other = 7;
    int* p = __getAddress(storage);
    int* q = __getAddress(other);
    report(p, p);
    report(p, q);
    printf("\n");
}

// Two references are identical when they refer to the same object, whatever the objects hold,
// and an object stays the same key when its state changes.
[noinline]
void testObjects()
{
    let a = new Node(1);
    let b = new Node(1);
    let c = a;
    printf("  references:");
    report(a, c);
    report(a, b);
    Dictionary<Node, int> byNode;
    byNode[a] = 1;
    byNode[b] = 2;
    byNode[c] = 3;
    a.value = 50;
    ArrayList<Node> nodes;
    nodes.append(b);
    nodes.append(a);
    nodes.append(b);
    printf(", dictionary: count %d, a %d, b %d, contains: %d", byNode.count, byNode[a].value,
        byNode[b].value, int(byNode.containsKey(new Node(50))));
    printf(", index of a: %d, of b: %d %d, of another: %d\n", nodes.indexOf(a).value,
        nodes.indexOf(b).value, nodes.lastIndexOf(b).value,
        int(nodes.indexOf(new Node(1)).hasValue));
}

Shape makeShape(int width, Color color, int point, Node owner)
{
    ArrayList<int> points;
    points.append(point);
    return Shape(Size(width, 2), color, points, owner);
}

// The methods that the compiler provides compare every field, with the relation of the type
// of the field.
[noinline]
void testStructs()
{
    printf("  cell:");
    report(Cell(1, "a", 0.5), Cell(1, "a", 0.5));
    report(Cell(1, "a", 0.5), Cell(2, "a", 0.5));
    report(Cell(1, "a", 0.5), Cell(1, "b", 0.5));
    report(Cell(1, "a", 0.0), Cell(1, "a", -0.0));
    printf(", size:");
    report(Size(1, 2), Size(1, 2));
    report(Size(1, 2), Size(2, 1));
    printf(", pair:");
    report(Pair<int>(1, 2), Pair<int>(1, 2));
    report(Pair<int>(1, 2), Pair<int>(1, 3));
    report(Pair<String>("x", "y"), Pair<String>("x", "y"));
    printf(", unit:");
    report(Unit(), Unit());
    printf("\n  shape:");
    let owner = new Node(1);
    let shape = makeShape(1, Color.Red, 5, owner);
    report(shape, makeShape(1, Color.Red, 5, owner));
    report(shape, makeShape(3, Color.Red, 5, owner));
    report(shape, makeShape(1, Color.Blue, 5, owner));
    report(shape, makeShape(1, Color.Red, 6, owner));
    report(shape, makeShape(1, Color.Red, 5, new Node(1)));
    printf(", own methods:");
    report(Tagged(1, 10), Tagged(1, 20));
    report(Tagged(1, 10), Tagged(2, 10));
    report(OnlyHash(1), OnlyHash(1));
    report(OnlyHash(1), OnlyHash(2));
    report(OnlyIdentical(1), OnlyIdentical(1));
    report(OnlyIdentical(1), OnlyIdentical(2));
    printf(", hash code: %d, comparisons: %d\n", int(OnlyHash(5).getHashCode()),
        OnlyIdentical.comparisonCount);
}

// A class that declares methods with the names of the two methods of `IHashable`. They are not
// its conformance, which is the identity of the object.
class Named
{
    int id = 0;
    HashCode getHashCode() { return HashCode(id); }
    bool isIdenticalTo(Named other) { return false; }
}

// A struct whose field is of such a class.
struct NamedHolder : IHashable
{
    Named named;
}

// A struct of bit fields, which hold the value of the struct like fields.
struct Flags : IHashable
{
    uint visible : 1;
    uint layer : 7;
}

Flags makeFlags(uint visible, uint layer)
{
    Flags flags = {};
    flags.visible = visible;
    flags.layer = layer;
    return flags;
}

// The methods that the compiler provides for a struct compare and hash each field by the
// conformance of its type, and not by a method of the same name that the type declares: the
// holder of an object stays identical to itself, and keeps its hash code when the state of
// the object changes. They compare and hash bit fields as well.
[noinline]
void testFields()
{
    NamedHolder holder;
    holder.named = new Named();
    let hashBefore = holder.getHashCode();
    holder.named.id = 5;
    printf("  same-named methods:");
    report(holder, holder);
    printf(" %d, bit fields:", int(hashBefore == holder.getHashCode()));
    report(makeFlags(0, 3), makeFlags(0, 3));
    report(makeFlags(0, 3), makeFlags(1, 3));
    report(makeFlags(1, 3), makeFlags(1, 4));
    printf("\n");
}

// A container is identical to another one with identical contents in the same order, whatever
// their capacities are and whether they share.
[noinline]
void testContainers()
{
    ArrayList<int> a;
    a.append(1);
    a.append(2);
    ArrayList<int> b;
    b.reserve(100);
    b.append(1);
    b.append(2);
    ArrayList<int> c = a;
    c.append(3);
    ArrayList<int> reversed;
    reversed.append(2);
    reversed.append(1);
    printf("  list:");
    report(a, b);
    report(a, c);
    report(a, reversed);
    report(ArrayList<int>(), ArrayList<int>());

    Dictionary<int, String> d;
    d[1] = "one";
    d[2] = "two";
    Dictionary<int, String> e;
    e[1] = "one";
    e[2] = "two";
    Dictionary<int, String> swapped;
    swapped[2] = "two";
    swapped[1] = "one";
    Dictionary<int, String> otherValue = d;
    otherValue[2] = "deux";
    printf(", dictionary:");
    report(d, e);
    report(d, swapped);
    report(d, otherValue);

    ArrayList<float> numbers;
    numbers.append(1.0);
    numbers.append(makeNaN(0.0f));
    numbers.append(-0.0);
    numbers.append(1.0);
    printf(", index of: %d %d %d %d, last: %d, absent: %d %d\n", numbers.indexOf(1.0).value,
        numbers.indexOf(makeNaN(0.0f)).value, numbers.indexOf(-0.0).value,
        numbers.lastIndexOf(-0.0).value, numbers.lastIndexOf(1.0).value,
        int(numbers.indexOf(0.0).hasValue), int(numbers.lastIndexOf(2.0).hasValue));
}

// Every conforming type is a key type.
[noinline]
void testKeys()
{
    Dictionary<float, int> byFloat;
    byFloat[0.0] = 1;
    byFloat[-0.0] = 2;
    byFloat[makeNaN(0.0f)] = 3;
    byFloat[makeNaN(0.0f)] = 4;
    Dictionary<Color, int> byColor;
    byColor[Color.Green] = 5;
    byColor[Color.Blue] = 6;
    byColor[Color.Green] = 7;
    Dictionary<int2, int> byVector;
    byVector[int2(1, 2)] = 8;
    byVector[int2(2, 1)] = 9;
    printf("  float: count %d, %d %d %d, color: count %d, %d %d, vector: %d %d %d\n",
        byFloat.count, byFloat[0.0].value, byFloat[-0.0].value, byFloat[makeNaN(0.0f)].value,
        byColor.count, byColor[Color.Green].value, byColor[Color.Blue].value,
        byVector[int2(1, 2)].value, byVector[int2(2, 1)].value,
        int(byVector.containsKey(int2(1, 1))));

    Dictionary<Cell, int> byCell;
    byCell[Cell(1, "a", 0.5)] = 10;
    byCell[Cell(1, "b", 0.5)] = 11;
    byCell[Cell(1, "a", 0.5)] = 12;
    Dictionary<Pair<Size>, int> byPair;
    byPair[Pair<Size>(Size(1, 2), Size(3, 4))] = 13;
    // `makeTuple` puts no constraint on its type parameters, so a string literal would make
    // the key a `Tuple<int, StaticString>`. The keys name `String`, the type in the dictionary.
    Dictionary<Tuple<int, String>, int> byTuple;
    byTuple[makeTuple(1, String("one"))] = 14;
    Dictionary<Optional<int>, int> byOptional;
    byOptional[none] = 15;
    byOptional[3] = 16;
    Dictionary<ArrayList<int>, int> byList;
    ArrayList<int> key;
    key.append(1);
    byList[key] = 17;
    key.append(2);
    byList[key] = 18;
    ArrayList<int> one;
    one.append(1);
    printf("  cell: count %d, %d %d, pair: %d %d, tuple: %d %d, optional: %d %d %d", byCell.count,
        byCell[Cell(1, "a", 0.5)].value, byCell[Cell(1, "b", 0.5)].value,
        byPair[Pair<Size>(Size(1, 2), Size(3, 4))].value,
        int(byPair.containsKey(Pair<Size>(Size(1, 2), Size(4, 3)))),
        byTuple[makeTuple(1, String("one"))].value,
        int(byTuple.containsKey(makeTuple(1, String("two")))),
        byOptional[none].value, byOptional[3].value, int(byOptional.containsKey(4)));
    printf(", list: count %d, %d %d\n", byList.count, byList[one].value, byList[key].value);
}

// `combineHash` depends on the order of its arguments, as a struct that writes `getHashCode`
// itself expects.
[noinline]
void testCombineHash()
{
    let ab = combineHash(1, 2);
    let ba = combineHash(2, 1);
    printf("  order matters: %d, repeatable: %d\n", int(ab != ba), int(ab == combineHash(1, 2)));
}

void endCase()
{
    printf("  live objects: %d\n", int(liveObjectCount()));
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("builtin types:\n");
    // CHECK-NEXT: builtin types:
    testBuiltinTypes();
    // CHECK-NEXT:   int: 1 0, uint8: 1 0, int64: 1 0, bool: 1 0
    // CHECK-NEXT:   float: 1 0, zeros: 1 0, nan: 1 0, double: 1 0, half: 1 0
    // CHECK-NEXT:   enum: 1 0 1 0, string: 1 0 1 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("composite types:\n");
    // CHECK-NEXT: composite types:
    testCompositeTypes();
    // CHECK-NEXT:   vector: 1 0 0 1, matrix: 1 0, array: 1 0, tuple: 1 0
    // CHECK-NEXT:   optional: 1 1 0 0, pointer: 1 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("objects:\n");
    // CHECK-NEXT: objects:
    testObjects();
    // CHECK-NEXT:   references: 1 0, dictionary: count 2, a 3, b 2, contains: 0, index of a: 1, of b: 0 2, of another: 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("structs:\n");
    // CHECK-NEXT: structs:
    testStructs();
    // CHECK-NEXT:   cell: 1 0 0 0, size: 1 0, pair: 1 0 1, unit: 1
    // CHECK-NEXT:   shape: 1 0 0 0 0, own methods: 1 0 1 0 1 0, hash code: 7, comparisons: 4
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("fields:\n");
    // CHECK-NEXT: fields:
    testFields();
    // CHECK-NEXT:   same-named methods: 1 1, bit fields: 1 0 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("containers:\n");
    // CHECK-NEXT: containers:
    testContainers();
    // CHECK-NEXT:   list: 1 0 0 1, dictionary: 1 0 0, index of: 0 1 2 2, last: 3, absent: 0 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("keys:\n");
    // CHECK-NEXT: keys:
    testKeys();
    // CHECK-NEXT:   float: count 3, 1 2 4, color: count 2, 7 6, vector: 8 9 0
    // CHECK-NEXT:   cell: count 2, 12 11, pair: 13 0, tuple: 14 0, optional: 15 16 0, list: count 2, 17 18
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("combineHash:\n");
    // CHECK-NEXT: combineHash:
    testCombineHash();
    // CHECK-NEXT:   order matters: 1, repeatable: 1
    endCase();
    // CHECK-NEXT:   live objects: 0
    return 0;
    // CHECK-NEXT: }
}
