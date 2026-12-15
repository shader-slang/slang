//TEST:EXECUTABLE:-experimental-feature -g

// Checks a `Dictionary` in a program that is compiled with debug information. A dictionary
// keeps its table in lists, whose elements it reads and writes when entries are added, found
// and removed, and all of that passes the checks of the lists. Reading the value of a key that
// the dictionary does not have ends the program with an error, after the output that the
// program has produced so far.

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
    for (int i = 0; i < table.getCount(); i++)
        sum += table.getKey(i) / 16 + table.getValue(i);
    printf("count %d, sum %d\n", table.getCount(), sum);
    printf("%d %d\n", table[16], table[99 * 16]);

    printf("%d\n", table[32]);
    printf("not reached: the program ended at the read\n");
    return 0;
}
