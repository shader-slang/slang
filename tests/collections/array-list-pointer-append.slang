//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that the program ends with an error when it appends to a list that
// `withElementPointer` has lent out. An append can move the elements to a larger array, which
// would leave the function with a pointer into the old one, so a lent list accepts no
// modification at all.

import slang.collections;

class Owner
{
    ArrayList<int> list;
}

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: `ArrayList` was modified during `withElementPointer`
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    let owner = new Owner();
    owner.list.append(1);
    owner.list.append(2);
    owner.list.withElementPointer((Ptr<int> p, int n) =>
    {
        printf("lent %d elements\n", n);
        // CHECK-NEXT: lent 2 elements
        owner.list.append(3);
        printf("not reached: the program ended at the append\n");
    });
    printf("not reached\n");
    return 0;
    // CHECK-NEXT: }
}
