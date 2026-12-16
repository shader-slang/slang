//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature -g

// Checks an `ArrayList` in a program that is compiled with debug information. The operations
// pass their checks at the lowest and at the highest index that they allow, and reading an
// element that the list does not have ends the program with an error, after the output that
// the program has produced so far.

import slang.collections;

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: `ArrayList` was read at index 1, which is out of range for count 1
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    var list = ArrayList<int>();

    // `insert` allows the index `count`, which adds the value at the end.
    list.insert(0, 20);
    list.insert(0, 10);
    list.insert(2, 30);
    list[0] = 11;
    list[2] = 31;
    list[1] += 2;
    printf("%d %d %d\n", list[0], list[1], list[2]);
    // CHECK-NEXT: 11 22 31
    printf("%d\n", list.removeAt(2));
    // CHECK-NEXT: 31
    printf("%d\n", list.removeAt(0));
    // CHECK-NEXT: 11

    // The list has one element, which is the fewest that `removeLast` allows.
    printf("%d\n", list.removeLast());
    // CHECK-NEXT: 22
    printf("count %d\n", list.count);
    // CHECK-NEXT: count 0

    // The list has one element again, so the read at index 1 is out of range.
    list.append(5);
    printf("%d\n", list[1]);
    printf("not reached: the program ended at the read\n");
    return 0;
    // CHECK-NEXT: }
}
