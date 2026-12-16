//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that the program ends with an error when it assigns to a list that
// `withElementPointer` has lent out. An assignment calls no function of the list, so the
// error is reported when the call returns. The pointer stays valid until then, because the
// call holds a reference to the array.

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
    // CHECK-NEXT: error: `ArrayList` was assigned to during `withElementPointer`
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    let owner = new Owner();
    owner.list.append(1);
    owner.list.append(2);
    owner.list.withElementPointer((Ptr<int> p, int n) =>
    {
        printf("lent %d elements\n", n);
        // CHECK-NEXT: lent 2 elements
        owner.list = ArrayList<int>();
        p[0] = 5;
        printf("wrote %d after the assignment\n", p[0]);
        // CHECK-NEXT: wrote 5 after the assignment
    });
    printf("not reached: the program ended when the call returned\n");
    return 0;
    // CHECK-NEXT: }
}
