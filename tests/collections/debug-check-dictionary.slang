//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature -g
#language slang 202c

// Checks a `Dictionary` in a program that is compiled with debug information. A dictionary has
// no precondition that a program checks: a key without an entry reads as `none`, and removing
// such a key does nothing. It keeps its entries and its table in lists, and what it does with
// those lists passes their checks when entries are added, replaced, found, removed and
// visited, and when the dictionary drops its removed entries and rebuilds its table.

import slang.collections;

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    var table = Dictionary<int, int>();

    // The table grows several times while the entries are added.
    for (int i = 0; i < 100; i++)
        table[i * 16] = i;

    // The removals leave more removed entries than entries, so the dictionary drops the
    // removed ones and rebuilds its table.
    for (int i = 0; i < 100; i += 2)
        table.remove(i * 16);
    table.remove(16);
    printf("removed 32 again: %d\n", int(table.remove(32)));
    // CHECK-NEXT: removed 32 again: 0

    // An assignment to a key that has an entry writes to the entry in place.
    table[99 * 16] = 100;

    int sum = 0;
    for (entry in table)
        sum += entry.key / 16 + entry.value;
    printf("count %d, sum %d\n", table.count, sum);
    // CHECK-NEXT: count 49, sum 4999
    printf("%d %d\n", table[48].value, table[99 * 16].value);
    // CHECK-NEXT: 3 100
    printf("has 16: %d, has 32: %d\n", int(table[16].hasValue), int(table[32].hasValue));
    // CHECK-NEXT: has 16: 0, has 32: 0

    // An entry that is added after the removals is the last one.
    table[16] = 1;
    int lastKey = -1;
    for (entry in table)
        lastKey = entry.key;
    printf("count %d, last key %d\n", table.count, lastKey);
    // CHECK-NEXT: count 50, last key 16
    return 0;
    // CHECK-NEXT: }
}
