//TEST:EXECUTABLE:-experimental-feature -g

// Checks a `Dictionary` in a program that is compiled with debug information. A dictionary
// keeps its table in lists, whose elements it reads and writes when entries are added, found
// and removed, and all of that passes the checks of the lists. A key without an entry reads
// as `none`, which is no error. Writing the value of an entry that the dictionary does not
// have ends the program with an error, after the output that the program has produced so far.

import slang.collections;

export __extern_cpp int main()
{
    var table = Dictionary<int, int>();

    // The table grows several times, and removing entries moves others to the slots and to
    // the entry numbers that become free.
    for (int i = 0; i < 100; i++)
        table[i * 16] = i;
    for (int i = 0; i < 100; i += 2)
        table.remove(i * 16);
    int sum = 0;
    for (int i = 0; i < table.count; i++)
        sum += table.keys[i] / 16 + table.values[i];
    printf("count %d, sum %d\n", table.count, sum);
    printf("%d %d\n", table[16].value, table[99 * 16].value);
    printf("has 32: %d\n", int(table[32].hasValue));

    // The last entry is the highest that a write through `values` allows.
    table.values[table.count - 1] += 1;
    printf("%d\n", table.values[table.count - 1]);

    table.values[table.count] = 1;
    printf("not reached: the program ended at the write\n");
    return 0;
}
