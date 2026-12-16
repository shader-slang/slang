//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature -g

// Checks a `Dictionary` in a program that is compiled with debug information. A dictionary
// keeps its table in lists, whose elements it reads and writes when entries are added, found
// and removed, and all of that passes the checks of the lists. A key without an entry reads
// as `none`, which is no error. Reading the value of an entry that the dictionary does not
// have ends the program with an error, after the output that the program has produced so far.

import slang.collections;

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: `Dictionary.values` was read at index 50, which is out of range for count 50
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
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
    // CHECK-NEXT: count 50, sum 5000
    printf("%d %d\n", table[16].value, table[99 * 16].value);
    // CHECK-NEXT: 1 99
    printf("has 32: %d\n", int(table[32].hasValue));
    // CHECK-NEXT: has 32: 0

    // The last entry is the highest that `values` allows.
    printf("%d\n", table.values[table.count - 1]);
    // CHECK-NEXT: 99

    // The read one entry after the last is out of range.
    printf("%d\n", table.values[table.count]);
    printf("not reached: the program ended at the read\n");
    return 0;
    // CHECK-NEXT: }
}
