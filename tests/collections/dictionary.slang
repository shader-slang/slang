//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature
#language slang 202c

// Checks `Dictionary<K, V>` of the `collections` module: lookups find what was stored, also
// after removals and when many keys share a home slot, the entries keep the order in which
// they were added, a copy of a dictionary has its own entries, dictionaries and lists nest in
// each other, a dictionary releases the references of an entry when the entry is removed or
// its value is replaced, the cursors of a dictionary and a loop over it visit each entry once,
// and a value that is an optional can be a stored `none`. Each case prints what it read, and
// `main` prints the number of objects that are still alive after each case, which must be
// zero.

import slang.collections;

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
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
    for (entry in dictionary)
        printf(" %d:%d", entry.key, entry.value);
    printf(" }");
}

void printNodes(Dictionary<int, Node> dictionary)
{
    printf(" {");
    for (entry in dictionary)
        printf(" %d:%d", entry.key, entry.value.value);
    printf(" }");
}

// Return the entry that a loop over `dictionary` visits after `position` other entries.
KeyValuePair<int, int> entryAt(Dictionary<int, int> dictionary, int position)
{
    var cursor = dictionary.makeCursor();
    for (int i = 0; i < position; i++)
        dictionary.readAndMoveNext(cursor);
    return dictionary.readAndMoveNext(cursor).value;
}

// Return the key of the entry that a loop over `dictionary` visits first.
K firstKey<K : IHashable, V>(Dictionary<K, V> dictionary)
{
    var cursor = dictionary.makeCursor();
    return dictionary.readAndMoveNext(cursor).value.key;
}

// A dictionary is a sequence of its entries for generic code.
int sumValues<S : IEnumerable<KeyValuePair<int, int>>>(S entries)
{
    int sum = 0;
    for (entry in entries)
        sum += entry.value;
    return sum;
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
    let last = entryAt(dictionary, 103);
    printf("  after growth: count %d, first: %d %d %d %d, then: %d %d, last: %d:%d\n",
        dictionary.count, entryAt(dictionary, 0).key, entryAt(dictionary, 1).key,
        entryAt(dictionary, 2).key, entryAt(dictionary, 3).key, entryAt(dictionary, 4).key,
        entryAt(dictionary, 5).key, last.key, last.value);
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
    int position = 0;
    for (entry in dictionary)
    {
        let odd = 2 * position + 1;
        if (entry.key == odd * 7919 && entry.value == odd)
            inOrder++;
        position++;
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
        int position = 0;
        for (entry in dictionary)
        {
            if (position >= count || entry.key.id != order[position] ||
                entry.value != values[order[position]])
                mismatches++;
            position++;
        }
        if (position != count)
            mismatches++;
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
    let built = String(NativeString("12"));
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
    for (entry in a)
        printf(" %d:%d", entry.key, entry.value.count);
    printf(", b:");
    for (entry in b)
        printf(" %d:%d", entry.key, entry.value.count);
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
    for (entry in outer)
    {
        printf(" %d:", entry.key);
        printEntries(entry.value);
    }
    printf(", copy:");
    for (entry in copy)
    {
        printf(" %d:", entry.key);
        printEntries(entry.value);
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
    let key = firstKey(dictionary);
    dictionary[key] = 9;
}

[noinline]
void removeFirstKey(inout Dictionary<Guard, int> dictionary)
{
    let key = firstKey(dictionary);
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
    for (entry in dictionary)
        printf(" %d:%d", entry.key.id, entry.value);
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

// The entries move when the dictionary grows, and when it drops the entries that were removed,
// which it does here once more entries are removed than are left. Each object is released once
// in the end.
[noinline]
void testGrowthOfReferences()
{
    Dictionary<Node, Node> dictionary;
    for (int i = 0; i < 100; i++)
        dictionary[new Node(i)] = new Node(i * 2);
    int result = 0;
    while (dictionary.count > 40)
    {
        let key = firstKey(dictionary);
        result += dictionary[key].value.value;
        dictionary.remove(key);
    }
    for (entry in dictionary)
        result += entry.key.value + entry.value.value;
    printf("  sum: %d\n", result);
}

// A removed entry keeps its place among the entries until the dictionary drops the removed
// entries, which it does when they outnumber the entries that are left and when the table is
// full. Lookups, the order of the entries and the count are the same before and after.
[noinline]
void testRemovedEntries()
{
    // More entries are removed than are left.
    Dictionary<int, int> dictionary;
    for (int i = 0; i < 100; i++)
        dictionary[i] = i * 3;
    for (int i = 0; i < 100; i++)
    {
        if (i % 10 != 7)
            dictionary.remove(i);
    }
    printf("  left:");
    printEntries(dictionary);
    int found = 0;
    for (int i = 0; i < 100; i++)
    {
        if (dictionary.containsKey(i))
            found++;
    }
    printf(", found: %d\n", found);

    // A key that was removed is added again as the last entry, and the entries that are
    // added afterwards follow it.
    dictionary[17] = none;
    dictionary[17] = 1;
    for (int i = 0; i < 20; i++)
        dictionary[200 + i] = i;
    printf("  count: %d, first: %d %d, then: %d:%d %d:%d, sum: %d\n", dictionary.count,
        entryAt(dictionary, 0).key, entryAt(dictionary, 1).key, entryAt(dictionary, 9).key,
        entryAt(dictionary, 9).value, entryAt(dictionary, 10).key,
        entryAt(dictionary, 10).value, sumValues(dictionary));

    // One key is removed and added again many times, so the removed entries fill the table
    // over and over while the dictionary holds five entries.
    Dictionary<int, int> small;
    for (int i = 0; i < 5; i++)
        small[i] = i;
    int mismatches = 0;
    for (int step = 0; step < 1000; step++)
    {
        let key = step % 5;
        if (!small.remove(key))
            mismatches++;
        if (small.containsKey(key) || small.count != 4)
            mismatches++;
        small[key] = step;
        if (small[key].value != step || small.count != 5)
            mismatches++;
    }
    printf("  small:");
    printEntries(small);
    printf(", mismatches: %d\n", mismatches);

    // A dictionary whose entries were all removed has no entry to visit.
    for (int i = 0; i < 5; i++)
        small.remove(i);
    int visited = 0;
    for (entry in small)
        visited++;
    printf("  after removing all: count %d, visited %d\n", small.count, visited);
}

// Print the entries that `readAndMoveNext` returns for `cursor` until it returns `none`.
void printRest(Dictionary<int, int> dictionary, inout Dictionary<int, int>.Cursor cursor)
{
    for (;;)
    {
        if (let entry = dictionary.readAndMoveNext(cursor))
            printf(" %d:%d", entry.key, entry.value);
        else
            break;
    }
}

// The cursors of a dictionary are independent of each other and step over the entries that
// were removed before they were made. A loop over a dictionary visits each entry once, its
// body can write to a copy of the dictionary, which leaves the dictionary as it is, and the
// loop holds no entry after it has ended.
[noinline]
void testIteration()
{
    // The first, a middle and the last entry are removed.
    Dictionary<int, int> squares;
    for (int i = 1; i <= 6; i++)
        squares[i] = i * i;
    squares.remove(1);
    squares.remove(4);
    squares.remove(6);

    var first = squares.makeCursor();
    printf("  the first cursor reads: %d", squares.readAndMoveNext(first).value.key);
    var second = squares.makeCursor();
    printf(", the second:");
    printRest(squares, second);
    printf(", then a value: %d", int(squares.readAndMoveNext(second).hasValue));

    printf(", the first goes on:");
    printRest(squares, first);
    printf("\n");

    // The body of a loop must not write to the dictionary that the loop visits. A copy is
    // another dictionary, and the first write to it gives it entries of its own.
    int visited = 0;
    var sums = squares;
    for (entry in squares)
    {
        visited++;
        sums[entry.key] = entry.value + entry.key;
    }
    printf("  visited: %d, the copy after the loop:", visited);
    printEntries(sums);
    printf(", the dictionary:");
    printEntries(squares);
    printf("\n");

    Dictionary<int, int> empty;
    for (entry in empty)
        visited = -1;
    printf("  visited after a loop over an empty dictionary: %d\n", visited);

    Dictionary<int, Guard> guards;
    guards[1] = new Guard(60);
    guards[2] = new Guard(61);
    printf("  the loop visits:");
    for (entry in guards)
    {
        printf(" %d", entry.value.id);
        break;
    }
    printf("\n  clear\n");
    guards.clear();
    printf("  after clear\n");
}

void printOptionalEntry(Dictionary<int, Optional<int>> dictionary, int key)
{
    if (let stored = dictionary[key])
    {
        if (let value = stored)
            printf(" %d:%d", key, value);
        else
            printf(" %d:none", key);
    }
    else
    {
        printf(" %d:absent", key);
    }
}

// The value type can be an optional. The subscript then has the type
// `Optional<Optional<int>>`: writing its own `none` removes the entry, and a value that is
// itself `none` is stored like any other value.
[noinline]
void testOptionalValues()
{
    Dictionary<int, Optional<int>> dictionary;
    dictionary[1] = Optional<int>(5);
    dictionary[2] = Optional<int>(none);
    dictionary[3] = Optional<int>(7);
    printf("  count: %d,", dictionary.count);
    for (int key = 1; key <= 4; key++)
        printOptionalEntry(dictionary, key);

    // Replacing a value with a stored `none` keeps the entry, and the `none` of the subscript
    // removes one.
    dictionary[3] = Optional<int>(none);
    dictionary[1] = none;
    dictionary[2] = none;
    printf(", then count: %d,", dictionary.count);
    for (int key = 1; key <= 4; key++)
        printOptionalEntry(dictionary, key);
    printf(", contains: %d %d\n", int(dictionary.containsKey(2)),
        int(dictionary.containsKey(3)));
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
    // CHECK-NEXT:   sum: 13080
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("removed entries:\n");
    // CHECK-NEXT: removed entries:
    testRemovedEntries();
    // CHECK-NEXT:   left: { 7:21 17:51 27:81 37:111 47:141 57:171 67:201 77:231 87:261 97:291 }, found: 10
    // CHECK-NEXT:   count: 30, first: 7 27, then: 17:1 200:0, sum: 1700
    // CHECK-NEXT:   small: { 0:995 1:996 2:997 3:998 4:999 }, mismatches: 0
    // CHECK-NEXT:   after removing all: count 0, visited 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("iteration:\n");
    // CHECK-NEXT: iteration:
    testIteration();
    // CHECK-NEXT:   the first cursor reads: 2, the second: 2:4 3:9 5:25, then a value: 0, the first goes on: 3:9 5:25
    // CHECK-NEXT:   visited: 3, the copy after the loop: { 2:6 3:12 5:30 }, the dictionary: { 2:4 3:9 5:25 }
    // CHECK-NEXT:   visited after a loop over an empty dictionary: 3
    // CHECK-NEXT:   create 60
    // CHECK-NEXT:   create 61
    // CHECK-NEXT:   the loop visits: 60
    // CHECK-NEXT:   clear
    // CHECK-NEXT:   destroy 60
    // CHECK-NEXT:   destroy 61
    // CHECK-NEXT:   after clear
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("optional values:\n");
    // CHECK-NEXT: optional values:
    testOptionalValues();
    // CHECK-NEXT:   count: 3, 1:5 2:none 3:7 4:absent, then count: 1, 1:absent 2:absent 3:none 4:absent, contains: 0 1
    endCase();
    // CHECK-NEXT:   live objects: 0
    return 0;
    // CHECK-NEXT: }
}
