//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that the program ends with an error when it keeps a copy of a list that it made
// while `withElementPointer` lent the list out. Such a copy shares the array that the
// function writes to through the pointer, and it is a copy of a list that is marked as lent.
// The error is reported when the call returns.

import slang.collections;

class Owner
{
    ArrayList<int> list;
    ArrayList<int> saved;
}

export __extern_cpp int main()
{
    // The output of the test lists the standard error before the standard output.
    // CHECK: result code = 1
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: error: `ArrayList` was copied during `withElementPointer`, and the copy still exists when the call returns
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    let owner = new Owner();
    owner.list.append(1);
    owner.list.append(2);
    owner.list.withElementPointer((Ptr<int> p, int n) =>
    {
        printf("lent %d elements\n", n);
        // CHECK-NEXT: lent 2 elements
        owner.saved = owner.list;
        printf("copied %d elements\n", owner.saved.count);
        // CHECK-NEXT: copied 2 elements
    });
    printf("not reached: the program ended when the call returned\n");
    return 0;
    // CHECK-NEXT: }
}
