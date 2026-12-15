//TEST:EXECUTABLE:-experimental-feature

// Checks `Dictionary<K, V>` of the `collections` module: lookups find what was stored, also
// after removals and when many keys share a home slot, the entries keep the order in which
// they were added, a copy of a dictionary has its own entries, `values[i]` modifies a value
// inside the dictionary, and a dictionary releases the references of an entry when the entry is
// removed or its value is replaced. Each case prints what it read, and `main` prints the number
// of objects that are still alive after each case, which must be zero.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

class Node
{
    int value;
    __init(int v) { value = v; }
}

// Prints when it is created and destroyed, so that the output shows when a dictionary releases
// it.
class Guard
{
    int id;
    __init(int i)
    {
        id = i;
        printf("  create %d\n", id);
    }
    __deinit { printf("  destroy %d\n", id); }
}

// A key with only four hash codes, so that the keys of a dictionary crowd into four home slots
// and every lookup walks past entries of other keys. The home slots are the last two and the
// first two of the table, whatever its size, so the walks wrap around the end of the table.
struct CrowdedKey : IHashable
{
    int id;
    __init(int i) { id = i; }
    bool isIdenticalTo(CrowdedKey other) { return id == other.id; }
    HashCode getHashCode() { return HashCode(id & 3) - 2u; }
}

struct Point
{
    int x;
    int y;
}

void printEntries(Dictionary<int, int> dictionary)
{
    printf(" {");
    for (int i = 0; i < dictionary.count; i++)
        printf(" %d:%d", dictionary.keys[i], dictionary.values[i]);
    printf(" }");
}

void printNodes(Dictionary<int, Node> dictionary)
{
    printf(" {");
    for (int i = 0; i < dictionary.count; i++)
        printf(" %d:%d", dictionary.keys[i], dictionary.values[i].value);
    printf(" }");
}

int valueOr(Dictionary<int, int> dictionary, int key, int fallback)
{
    if (let value = dictionary[key])
        return value;
    return fallback;
}

void bump(inout int value)
{
    value += 10;
}

void setX(inout Point point)
{
    point.x = 99;
}

[noinline]
void testBasics()
{
    Dictionary<int, int> dictionary;
    printf("  empty: count %d, contains %d, value %d\n", dictionary.count,
        int(dictionary.containsKey(1)), valueOr(dictionary, 1, -1));
    dictionary[1] = 10;
    dictionary[-2] = 20;
    dictionary[300] = 30;
    dictionary[1] = 11;
    dictionary[300] = valueOr(dictionary, 300, 0) + 5;
    printf("  entries:");
    printEntries(dictionary);
    printf(", lookups: %d %d %d, contains: %d %d, missing: %d %d\n", dictionary[1].value,
        dictionary[-2].value, dictionary[300].value, int(dictionary.containsKey(-2)),
        int(dictionary.containsKey(2)), valueOr(dictionary, 2, -1),
        int(dictionary[2].hasValue));
}

// Every builtin integer type is a key, and keys that differ only in their high bits are
// different keys.
[noinline]
void testIntegerKeys()
{
    let high = int64_t(1) << 40;
    Dictionary<int64_t, int> wide;
    wide[-5] = 1;
    wide[high] = 2;
    wide[high + 1] = 3;
    Dictionary<uint8_t, int> narrow;
    narrow[200] = 4;
    printf("  wide: %d %d %d, contains: %d %d, narrow: %d, contains: %d\n", wide[-5].value,
        wide[high].value, wide[high + 1].value, int(wide.containsKey(0)),
        int(wide.containsKey(high * 2)), narrow[200].value, int(narrow.containsKey(100)));
}

// Removing an entry, with `remove` or by writing `none`, leaves the other entries in their
// order.
[noinline]
void testRemove()
{
    Dictionary<int, int> dictionary;
    for (int i = 1; i <= 5; i++)
        dictionary[i] = i * 10;
    let removed = dictionary.remove(2);
    printf("  removed: %d,", int(removed));
    printEntries(dictionary);
    let removedLast = dictionary.remove(5);
    let removedAgain = dictionary.remove(5);
    printf(", then: %d %d,", int(removedLast), int(removedAgain));
    printEntries(dictionary);
    dictionary[3] = none;
    dictionary[9] = none;
    printf(", after none:");
    printEntries(dictionary);
    printf(", contains: %d %d %d\n", int(dictionary.containsKey(2)),
        int(dictionary.containsKey(4)), int(dictionary.containsKey(3)));
    dictionary.clear();
    dictionary[7] = 70;
    printf("  after clear:");
    printEntries(dictionary);
    printf("\n");
}

// The entries are in the order in which they were added: replacing a value does not move its
// entry, a key that is added again after it was removed is the last entry, and the table
// growing changes nothing. `addIfNotExists` adds an entry only for a key that has none.
[noinline]
void testOrder()
{
    Dictionary<int, int> dictionary;
    dictionary[30] = 1;
    dictionary[10] = 2;
    dictionary[20] = 3;
    dictionary[10] = 4;
    dictionary.remove(30);
    dictionary[30] = 5;
    let addedNew = dictionary.addIfNotExists(40, 6);
    let addedOld = dictionary.addIfNotExists(10, 7);
    printf("  entries:");
    printEntries(dictionary);
    printf(", added: %d %d\n", int(addedNew), int(addedOld));
    for (int i = 0; i < 100; i++)
        dictionary[1000 - i] = i;
    printf("  after growth: count %d, first: %d %d %d %d, then: %d %d, last: %d:%d\n",
        dictionary.count, dictionary.keys[0], dictionary.keys[1], dictionary.keys[2],
        dictionary.keys[3], dictionary.keys[4], dictionary.keys[5], dictionary.keys[103],
        dictionary.values[103]);
}

// The table grows with the dictionary, and every key is found before and after removals. The
// entries that are left are in the order in which they were added.
[noinline]
void testManyKeys()
{
    Dictionary<int, int> dictionary;
    for (int i = 0; i < 1000; i++)
        dictionary[i * 7919] = i;
    int found = 0;
    for (int i = 0; i < 1000; i++)
    {
        if (valueOr(dictionary, i * 7919, -1) == i)
            found++;
    }
    for (int i = 0; i < 1000; i += 2)
        dictionary.remove(i * 7919);
    int foundOdd = 0;
    int foundEven = 0;
    for (int i = 0; i < 1000; i++)
    {
        if (valueOr(dictionary, i * 7919, -1) == i)
        {
            if ((i & 1) == 1)
                foundOdd++;
            else
                foundEven++;
        }
    }
    int inOrder = 0;
    for (int i = 0; i < dictionary.count; i++)
    {
        let odd = 2 * i + 1;
        if (dictionary.keys[i] == odd * 7919 && dictionary.values[i] == odd)
            inOrder++;
    }
    printf("  found: %d, after removals: count %d, odd %d, even %d, absent %d, in order %d\n",
        found, dictionary.count, foundOdd, foundEven, int(dictionary.containsKey(7918)),
        inOrder);
}

// A sequence of writes and removals with keys that crowd into four home slots gives the same
// contents, in the same order, as arrays that are indexed by the key and a list of the keys in
// the order in which they were added.
[noinline]
void testCrowdedKeys()
{
    Dictionary<CrowdedKey, int> dictionary;
    bool present[64];
    int values[64];
    int order[64];
    for (int i = 0; i < 64; i++)
    {
        present[i] = false;
        values[i] = 0;
        order[i] = 0;
    }
    int count = 0;
    int mismatches = 0;
    uint state = 12345;
    for (int step = 0; step < 4000; step++)
    {
        state = state * 1664525u + 1013904223u;
        let id = int((state >> 16) & 63);
        let key = CrowdedKey(id);
        let choice = (state >> 24) & 7;
        if (choice < 5)
        {
            // One insertion in five uses `addIfNotExists`, which leaves the value of an entry
            // that exists alone.
            if (choice == 0)
            {
                let added = dictionary.addIfNotExists(key, step);
                if (added == present[id])
                    mismatches++;
                if (!present[id])
                    values[id] = step;
            }
            else
            {
                dictionary[key] = step;
                values[id] = step;
            }
            if (!present[id])
            {
                order[count] = id;
                count++;
            }
            present[id] = true;
        }
        else
        {
            // One removal in three calls `remove`, and the others write `none`.
            bool removed = present[id];
            if (choice == 5)
                removed = dictionary.remove(key);
            else
                dictionary[key] = none;
            if (removed != present[id])
                mismatches++;
            if (present[id])
            {
                int position = 0;
                while (order[position] != id)
                    position++;
                count--;
                for (int i = position; i < count; i++)
                    order[i] = order[i + 1];
            }
            present[id] = false;
        }
        if (dictionary.count != count)
            mismatches++;

        // Every key is checked after every tenth step.
        if (step % 10 != 0)
            continue;
        for (int i = 0; i < 64; i++)
        {
            let value = dictionary[CrowdedKey(i)];
            if (value.hasValue != present[i])
                mismatches++;
            else if (present[i] && value.value != values[i])
                mismatches++;
        }
        for (int i = 0; i < count; i++)
        {
            if (dictionary.keys[i].id != order[i] || dictionary.values[i] != values[order[i]])
                mismatches++;
        }
    }
    printf("  mismatches: %d, count: %d\n", mismatches, dictionary.count);
}

// A write to a dictionary that shares its storage with a copy leaves the copy unchanged.
[noinline]
void testCopyOnWrite()
{
    Dictionary<int, int> a;
    a[1] = 10;
    a[2] = 20;
    Dictionary<int, int> b = a;
    b[1] = 11;
    b[3] = 30;
    Dictionary<int, int> c = a;
    c.remove(1);
    Dictionary<int, int> d = a;
    d.clear();
    Dictionary<int, int> e = a;
    e.values[1] = 21;
    a[4] = 40;
    printf("  a:");
    printEntries(a);
    printf(", b:");
    printEntries(b);
    printf(", c:");
    printEntries(c);
    printf(", d:");
    printEntries(d);
    printf(", e:");
    printEntries(e);
    printf("\n");
}

[noinline]
int readAndWrite(Dictionary<int, int> source, inout Dictionary<int, int> target)
{
    target[1] = 99;
    target[5] = 50;
    return source[1].value + source.count * 1000;
}

// A function modifies the dictionary of its caller only through an `inout` parameter, and a
// parameter that it reads is a value of its own, also when the caller passes the same
// dictionary for both.
[noinline]
void testParameters()
{
    Dictionary<int, int> a;
    a[1] = 10;
    let seen = readAndWrite(a, a);
    printf("  a:");
    printEntries(a);
    printf(", the function saw: %d\n", seen);
}

// The dictionary holds a reference to each node, and a copy of the dictionary holds its own.
[noinline]
void testNodes()
{
    Dictionary<int, Node> a;
    for (int i = 1; i <= 4; i++)
        a[i] = new Node(i * 10);
    let kept = a[2].value;
    a[2] = new Node(25);
    Dictionary<int, Node> b = a;
    b[1] = new Node(15);
    b.remove(3);
    a.remove(4);
    printf("  a:");
    printNodes(a);
    printf(", b:");
    printNodes(b);
    printf(", kept: %d\n", kept.value);
}

// A string is a key by its bytes, so a string that the program builds finds the entry of a
// literal with the same characters.
[noinline]
void testStringKeys()
{
    Dictionary<String, int> dictionary;
    dictionary["one"] = 1;
    dictionary["two"] = 2;
    dictionary["three"] = 3;
    dictionary["12"] = 12;
    dictionary["two"] = 22;
    let built = String(12);
    let removed = dictionary.remove("one");
    printf("  count: %d, two: %d, three: %d, built: %d, contains: %d %d %d, removed: %d\n",
        dictionary.count, dictionary["two"].value, dictionary["three"].value,
        dictionary[built].value, int(dictionary.containsKey("one")),
        int(dictionary.containsKey("")), int(dictionary.containsKey("thre")), int(removed));
}

// A value can be a list. Reading it gives a copy, which is copied on write, and writing the
// copy back replaces the value.
[noinline]
void testListValues()
{
    Dictionary<int, ArrayList<int>> a;
    for (int i = 0; i < 3; i++)
    {
        ArrayList<int> list;
        for (int j = 0; j <= i; j++)
            list.append(i * 10 + j);
        a[i] = list;
    }
    var b = a;
    var modified = b[2].value;
    modified.append(99);
    b[2] = modified;
    b.remove(0);
    printf("  a:");
    for (int i = 0; i < a.count; i++)
        printf(" %d:%d", a.keys[i], a.values[i].count);
    printf(", b:");
    for (int i = 0; i < b.count; i++)
        printf(" %d:%d", b.keys[i], b.values[i].count);
    printf(", last of each: %d %d\n", a[2].value[2], b[2].value[3]);
}

// `values[i]` names the value inside the dictionary: an assignment to a part of it, a mutating
// call on it and an `inout` parameter modify the entry without copying the value, and leave a
// copy of the dictionary alone. The capacity of a row shows that the row was not copied: a row
// that is copied gets no more room than it needs.
[noinline]
void testValuesInPlace()
{
    Dictionary<int, ArrayList<int>> rows;
    {
        ArrayList<int> row;
        row.reserve(8);
        row.append(1);
        row.append(2);
        rows[5] = row;
    }
    let capacityBefore = rows.values[0].capacity;
    rows.values[0].append(3);
    rows.values[0][0] = 10;
    bump(rows.values[0][1]);
    let capacityAfter = rows.values[0].capacity;
    let copy = rows;
    rows.values[0][0] = 20;
    Dictionary<int, Point> points;
    points[1] = Point(1, 1);
    points.values[0].y = 9;
    setX(points.values[0]);
    printf("  rows: %d %d %d %d, capacities: %d %d, copy: %d, points: %d %d\n",
        rows.values[0].count, rows.values[0][0], rows.values[0][1], rows.values[0][2],
        capacityBefore, capacityAfter, copy.values[0][0], points[1].value.x,
        points[1].value.y);
}

// `values` has a `ref` accessor, so a program can assign to it as a whole. The assignment
// replaces the keys together with the values: the dictionary becomes a copy of the one that
// the values came from, and every key that it reports still has a value.
[noinline]
void testWholeValues()
{
    Dictionary<int, int> target;
    target[3] = 30;
    Dictionary<int, int> empty;
    target.values = empty.values;
    printf("  from empty: count %d, has 3: %d", target.count, int(target.containsKey(3)));

    Dictionary<int, int> source;
    source[7] = 70;
    source[8] = 80;
    target[3] = 31;
    target.values = source.values;
    target.values[0] = 71;
    printf(", from two: count %d, keys %d %d, values %d %d, has 3: %d, source: %d\n",
        target.count, target.keys[0], target.keys[1], target[7].value, target[8].value,
        int(target.containsKey(3)), source[7].value);
}

// A dictionary releases a value when its entry is removed or the value is replaced, and not
// later.
[noinline]
void testGuards()
{
    Dictionary<int, Guard> dictionary;
    for (int i = 0; i < 5; i++)
        dictionary[i] = new Guard(i);
    printf("  replace 1\n");
    dictionary[1] = new Guard(11);
    printf("  remove 0\n");
    dictionary.remove(0);
    printf("  write none to 3\n");
    dictionary[3] = none;
    printf("  replace the value of entry 0\n");
    dictionary.values[0] = new Guard(12);
    printf("  keep 2\n");
    let kept = dictionary[2].value;
    printf("  clear\n");
    dictionary.clear();
    printf("  end of the scope of %d\n", kept.id);
}

void endCase()
{
    printf("  live objects: %d\n", int(liveObjectCount()));
}

export __extern_cpp int main()
{
    printf("basics:\n");
    testBasics();
    endCase();
    printf("integer keys:\n");
    testIntegerKeys();
    endCase();
    printf("remove:\n");
    testRemove();
    endCase();
    printf("order:\n");
    testOrder();
    endCase();
    printf("many keys:\n");
    testManyKeys();
    endCase();
    printf("crowded keys:\n");
    testCrowdedKeys();
    endCase();
    printf("copy on write:\n");
    testCopyOnWrite();
    endCase();
    printf("parameters:\n");
    testParameters();
    endCase();
    printf("nodes:\n");
    testNodes();
    endCase();
    printf("string keys:\n");
    testStringKeys();
    endCase();
    printf("list values:\n");
    testListValues();
    endCase();
    printf("values in place:\n");
    testValuesInPlace();
    endCase();
    printf("whole values:\n");
    testWholeValues();
    endCase();
    printf("guards:\n");
    testGuards();
    endCase();
    return 0;
}
