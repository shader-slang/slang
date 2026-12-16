//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that the program ends with an error when it clears a list that `withElementPointer`
// has lent out. The call shares the array of the list, and `clear` gives up an array that is
// shared, which would leave the function with a pointer into an array that the list no longer
// has.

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
        owner.list.clear();
        printf("not reached: the program ended at the clear\n");
    });
    printf("not reached\n");
    return 0;
    // CHECK-NEXT: }
}
