//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks that the program ends with an error when it assigns a list with elements to a list
// that `lendElementPointer` has lent out. The list gets its own elements back when the call
// returns, so the elements that were assigned would be lost. The error is reported when the
// call returns, and the pointer stays valid until then, because the call holds the array.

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
    // CHECK-NEXT: error: `ArrayList` was modified during `lendElementPointer`: its `count` is 3 when the call returns, and the list has to be empty then
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    let owner = new Owner();
    owner.list.append(1);
    owner.list.append(2);
    var other = ArrayList<int>();
    other.append(7);
    other.append(8);
    other.append(9);
    owner.list.lendElementPointer((Ptr<int> p, int n) =>
    {
        printf("lent %d elements\n", n);
        // CHECK-NEXT: lent 2 elements
        owner.list = other;
        p[0] = 5;
        printf("wrote %d after the assignment\n", p[0]);
        // CHECK-NEXT: wrote 5 after the assignment
    });
    printf("not reached: the program ended when the call returned\n");
    return 0;
    // CHECK-NEXT: }
}
