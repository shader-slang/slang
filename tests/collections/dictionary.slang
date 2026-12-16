//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks `Dictionary<K, V>` of the `collections` module: lookups find what was stored, also
// after removals and when many keys share a home slot, the entries keep the order in which
// they were added, a copy of a dictionary has its own entries, dictionaries and lists nest in
// each other, a dictionary releases the references of an entry when the entry is removed or
// its value is replaced, and the `keys` and `values` that a program keeps do not change with
// the dictionary. Each case prints what it read, and `main` prints the number of objects that
// are still alive after each case, which must be zero.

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
    e.addIfNotExists(5, 50);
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
    printf("  keep 2\n");
    let kept = dictionary[2].value;
    printf("  clear\n");
    dictionary.clear();
    printf("  end of the scope of %d\n", kept.id);
}

// A value can be a dictionary, and a dictionary can be an element of a list. A copy of the
// outer container shares the inner dictionaries, and a write to an inner dictionary of one
// outer container leaves the other outer container unchanged.
[noinline]
void testNestedDictionaries()
{
    Dictionary<int, Dictionary<int, int>> outer;
    for (int i = 0; i < 3; i++)
    {
        Dictionary<int, int> inner;
        for (int j = 0; j <= i; j++)
            inner[j] = i * 10 + j;
        outer[i] = inner;
    }
    var copy = outer;
    var modified = copy[2].value;
    modified[7] = 77;
    modified.remove(0);
    copy[2] = modified;
    copy.remove(1);
    printf("  outer:");
    for (int i = 0; i < outer.count; i++)
    {
        printf(" %d:", outer.keys[i]);
        printEntries(outer.values[i]);
    }
    printf(", copy:");
    for (int i = 0; i < copy.count; i++)
    {
        printf(" %d:", copy.keys[i]);
        printEntries(copy.values[i]);
    }
    printf("\n");

    // An element of a list is modified where it is, so a write to a dictionary in a list goes
    // to the dictionary that the list holds.
    ArrayList<Dictionary<int, int>> list;
    for (int i = 0; i < 2; i++)
    {
        Dictionary<int, int> element;
        element[i] = i + 1;
        list.append(element);
    }
    let listCopy = list;
    list[0][5] = 50;
    list[1][1] = none;
    list[1].addIfNotExists(6, 60);
    printf("  list:");
    for (int i = 0; i < list.count; i++)
        printEntries(list[i]);
    printf(", copy:");
    for (int i = 0; i < listCopy.count; i++)
        printEntries(listCopy[i]);
    printf("\n");
}

[noinline]
void replaceFirstValue(inout Dictionary<Guard, int> dictionary)
{
    let key = dictionary.keys[0];
    dictionary[key] = 9;
}

[noinline]
void removeFirstKey(inout Dictionary<Guard, int> dictionary)
{
    let key = dictionary.keys[0];
    dictionary.remove(key);
}

// An object is a key by its identity, and the dictionary holds it: the key is released with
// its entry, and not when the value of the entry is replaced.
[noinline]
void testGuardKeys()
{
    Dictionary<Guard, int> dictionary;
    for (int i = 0; i < 3; i++)
        dictionary[new Guard(20 + i)] = i;
    printf("  replace the value of the first key\n");
    replaceFirstValue(dictionary);
    printf("  remove the first key\n");
    removeFirstKey(dictionary);
    printf("  left:");
    for (int i = 0; i < dictionary.count; i++)
        printf(" %d:%d", dictionary.keys[i].id, dictionary.values[i]);
    printf("\n  end of the scope\n");
}

// A value that is a list holds its objects for the dictionary. They are released when the
// entry is removed or the list is replaced, unless a copy of the dictionary still holds the
// list, and a dictionary that shares its storage with a copy releases nothing when it is
// cleared.
[noinline]
void testGuardLists()
{
    Dictionary<int, ArrayList<Guard>> lists;
    for (int i = 0; i < 2; i++)
    {
        ArrayList<Guard> list;
        list.append(new Guard(30 + i * 10));
        list.append(new Guard(31 + i * 10));
        lists[i] = list;
    }
    {
        let copy = lists;
        printf("  remove 0 from the first\n");
        lists.remove(0);
        printf("  end of the scope of the copy, which has %d entries\n", copy.count);
    }
    printf("  replace the list of 1\n");
    lists[1] = ArrayList<Guard>();
    printf("  add a list to 2\n");
    {
        ArrayList<Guard> list;
        list.append(new Guard(50));
        lists[2] = list;
    }
    {
        let copy = lists;
        printf("  clear the first\n");
        lists.clear();
        printf("  end of the scope of the copy, which has %d entries\n", copy.count);
    }
    printf("  end of the scope of the first\n");
}

// The entries move when the dictionary grows and when an entry before them is removed, and
// each object is released once in the end.
[noinline]
void testGrowthOfReferences()
{
    Dictionary<Node, Node> dictionary;
    for (int i = 0; i < 100; i++)
        dictionary[new Node(i)] = new Node(i * 2);
    int result = 0;
    while (dictionary.count > 50)
    {
        let key = dictionary.keys[0];
        result += dictionary[key].value.value;
        dictionary.remove(key);
    }
    for (int i = 0; i < dictionary.count; i++)
        result += dictionary.keys[i].value + dictionary.values[i].value;
    printf("  sum: %d\n", result);
}

int sumKeys(Dictionary<int, int>.Keys keys, int count)
{
    int sum = 0;
    for (int i = 0; i < count; i++)
        sum += keys[i];
    return sum;
}

Dictionary<int, int>.Values valuesOf(Dictionary<int, int> dictionary)
{
    return dictionary.values;
}

// `keys` and `values` are values: what a program read from the property has the keys and the
// values that the dictionary had then, whatever happens to the dictionary afterwards, and it
// keeps the objects alive that it refers to.
[noinline]
void testKeptKeysAndValues()
{
    Dictionary<int, int> squares;
    for (int i = 1; i <= 4; i++)
        squares[i] = i * i;
    let keys = squares.keys;
    let values = squares.values;
    let count = squares.count;

    // The dictionary is modified in every way: a value is written, an entry is removed and
    // entries are added.
    squares[2] = 400;
    squares.remove(1);
    squares[9] = 81;
    squares[10] = 100;
    printf("  kept keys: %d %d %d %d, sum: %d, kept values: %d %d %d %d, dictionary:", keys[0],
        keys[1], keys[2], keys[3], sumKeys(keys, count), values[0], values[1], values[2],
        values[3]);
    printEntries(squares);
    printf("\n");

    let returned = valuesOf(squares);
    squares.clear();
    printf("  returned values: %d %d, count after clear: %d\n", returned[0], returned[4],
        squares.count);

    Dictionary<int, Guard> guards;
    guards[1] = new Guard(60);
    guards[2] = new Guard(61);
    let keptGuards = guards.values;
    printf("  clear\n");
    guards.clear();
    printf("  end of the scope of the kept values of %d and %d\n", keptGuards[0].id,
        keptGuards[1].id);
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
    printf("basics:\n");
    // CHECK-NEXT: basics:
    testBasics();
    // CHECK-NEXT:   empty: count 0, contains 0, value -1
    // CHECK-NEXT:   entries: { 1:11 -2:20 300:35 }, lookups: 11 20 35, contains: 1 0, missing: -1 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("integer keys:\n");
    // CHECK-NEXT: integer keys:
    testIntegerKeys();
    // CHECK-NEXT:   wide: 1 2 3, contains: 0 0, narrow: 4, contains: 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("remove:\n");
    // CHECK-NEXT: remove:
    testRemove();
    // CHECK-NEXT:   removed: 1, { 1:10 3:30 4:40 5:50 }, then: 1 0, { 1:10 3:30 4:40 }, after none: { 1:10 4:40 }, contains: 0 1 0
    // CHECK-NEXT:   after clear: { 7:70 }
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("order:\n");
    // CHECK-NEXT: order:
    testOrder();
    // CHECK-NEXT:   entries: { 10:4 20:3 30:5 40:6 }, added: 1 0
    // CHECK-NEXT:   after growth: count 104, first: 10 20 30 40, then: 1000 999, last: 901:99
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("many keys:\n");
    // CHECK-NEXT: many keys:
    testManyKeys();
    // CHECK-NEXT:   found: 1000, after removals: count 500, odd 500, even 0, absent 0, in order 500
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("crowded keys:\n");
    // CHECK-NEXT: crowded keys:
    testCrowdedKeys();
    // CHECK-NEXT:   mismatches: 0, count: 48
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("copy on write:\n");
    // CHECK-NEXT: copy on write:
    testCopyOnWrite();
    // CHECK-NEXT:   a: { 1:10 2:20 4:40 }, b: { 1:11 2:20 3:30 }, c: { 2:20 }, d: { }, e: { 1:10 2:20 5:50 }
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("parameters:\n");
    // CHECK-NEXT: parameters:
    testParameters();
    // CHECK-NEXT:   a: { 1:99 5:50 }, the function saw: 1010
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("nodes:\n");
    // CHECK-NEXT: nodes:
    testNodes();
    // CHECK-NEXT:   a: { 1:10 2:25 3:30 }, b: { 1:15 2:25 4:40 }, kept: 20
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("string keys:\n");
    // CHECK-NEXT: string keys:
    testStringKeys();
    // CHECK-NEXT:   count: 3, two: 22, three: 3, built: 12, contains: 0 0 0, removed: 1
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("list values:\n");
    // CHECK-NEXT: list values:
    testListValues();
    // CHECK-NEXT:   a: 0:1 1:2 2:3, b: 1:2 2:4, last of each: 22 99
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("nested dictionaries:\n");
    // CHECK-NEXT: nested dictionaries:
    testNestedDictionaries();
    // CHECK-NEXT:   outer: 0: { 0:0 } 1: { 0:10 1:11 } 2: { 0:20 1:21 2:22 }, copy: 0: { 0:0 } 2: { 1:21 2:22 7:77 }
    // CHECK-NEXT:   list: { 0:1 5:50 } { 6:60 }, copy: { 0:1 } { 1:2 }
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("guards:\n");
    // CHECK-NEXT: guards:
    testGuards();
    // CHECK-NEXT:   create 0
    // CHECK-NEXT:   create 1
    // CHECK-NEXT:   create 2
    // CHECK-NEXT:   create 3
    // CHECK-NEXT:   create 4
    // CHECK-NEXT:   replace 1
    // CHECK-NEXT:   create 11
    // CHECK-NEXT:   destroy 1
    // CHECK-NEXT:   remove 0
    // CHECK-NEXT:   destroy 0
    // CHECK-NEXT:   write none to 3
    // CHECK-NEXT:   destroy 3
    // CHECK-NEXT:   keep 2
    // CHECK-NEXT:   clear
    // CHECK-NEXT:   destroy 11
    // CHECK-NEXT:   destroy 4
    // CHECK-NEXT:   end of the scope of 2
    // CHECK-NEXT:   destroy 2
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("guard keys:\n");
    // CHECK-NEXT: guard keys:
    testGuardKeys();
    // CHECK-NEXT:   create 20
    // CHECK-NEXT:   create 21
    // CHECK-NEXT:   create 22
    // CHECK-NEXT:   replace the value of the first key
    // CHECK-NEXT:   remove the first key
    // CHECK-NEXT:   destroy 20
    // CHECK-NEXT:   left: 21:1 22:2
    // CHECK-NEXT:   end of the scope
    // CHECK-NEXT:   destroy 21
    // CHECK-NEXT:   destroy 22
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("guard lists:\n");
    // CHECK-NEXT: guard lists:
    testGuardLists();
    // CHECK-NEXT:   create 30
    // CHECK-NEXT:   create 31
    // CHECK-NEXT:   create 40
    // CHECK-NEXT:   create 41
    // CHECK-NEXT:   remove 0 from the first
    // CHECK-NEXT:   end of the scope of the copy, which has 2 entries
    // CHECK-NEXT:   destroy 30
    // CHECK-NEXT:   destroy 31
    // CHECK-NEXT:   replace the list of 1
    // CHECK-NEXT:   destroy 40
    // CHECK-NEXT:   destroy 41
    // CHECK-NEXT:   add a list to 2
    // CHECK-NEXT:   create 50
    // CHECK-NEXT:   clear the first
    // CHECK-NEXT:   end of the scope of the copy, which has 2 entries
    // CHECK-NEXT:   destroy 50
    // CHECK-NEXT:   end of the scope of the first
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("growth of references:\n");
    // CHECK-NEXT: growth of references:
    testGrowthOfReferences();
    // CHECK-NEXT:   sum: 13625
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("kept keys and values:\n");
    // CHECK-NEXT: kept keys and values:
    testKeptKeysAndValues();
    // CHECK-NEXT:   kept keys: 1 2 3 4, sum: 10, kept values: 1 4 9 16, dictionary: { 2:400 3:9 4:16 9:81 10:100 }
    // CHECK-NEXT:   returned values: 400 100, count after clear: 0
    // CHECK-NEXT:   create 60
    // CHECK-NEXT:   create 61
    // CHECK-NEXT:   clear
    // CHECK-NEXT:   end of the scope of the kept values of 60 and 61
    // CHECK-NEXT:   destroy 60
    // CHECK-NEXT:   destroy 61
    endCase();
    // CHECK-NEXT:   live objects: 0
    return 0;
    // CHECK-NEXT: }
}
