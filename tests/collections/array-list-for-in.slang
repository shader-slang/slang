//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks the loop `for (x in list)` over an `ArrayList<T>`: the loop visits the elements in the
// order of their indices, it visits the elements that the list had when the loop began even
// when the body modifies the list, and the iterator gives up the array of the list when the
// loop ends. `main` prints the number of objects that are still alive after each case, which
// must be zero.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// Prints when it is created and destroyed, so that the output shows when the loop releases it.
class Guard
{
    int id;
    __init(int i)
    {
        id = i;
        printf("  create %d\n", id);
    }
    __deinit { printf("  destroy %d\n", id); }
}

// The sum of the elements of `sequence`, which is zero when it has none.
[noinline]
int sum<S : IEnumerable<int>>(S sequence)
{
    int result = 0;
    for (x in sequence)
        result += x;
    return result;
}

// The first element of `list` that is greater than `limit`, or -1 when there is none.
[noinline]
int firstAbove(ArrayList<int> list, int limit)
{
    for (x in list)
    {
        if (x > limit)
            return x;
    }
    return -1;
}

// Prints what loops over a list of integers find: no element for a list without an array,
// and for a list of five the elements but the one that `continue` skips, their sum from a
// generic function, and the first element above a limit, which a `return` in the loop gives.
[noinline]
void testInts()
{
    ArrayList<int> list;
    // A list without an array has no elements to visit.
    for (x in list)
        printf("  unexpected element %d\n", x);

    for (int i = 1; i <= 5; i++)
        list.append(i * i);
    printf("  elements:");
    for (x in list)
    {
        if (x == 9)
            continue;
        printf(" %d", x);
    }
    printf("\n  sum: %d, first above 10: %d, first above 30: %d\n", sum(list), firstAbove(list, 10),
        firstAbove(list, 30));
}

// The loop holds a copy of the list, so the body can modify the list without changing the
// elements that the loop visits.
[noinline]
void testModifyDuringLoop()
{
    ArrayList<int> list;
    list.reserve(16);
    for (int i = 1; i <= 3; i++)
        list.append(i);

    printf("  visited:");
    for (x in list)
    {
        list.append(x * 10);
        printf(" %d", x);
    }
    printf("\n  list:");
    for (x in list)
        printf(" %d", x);
    // The first `append` in the loop copied the elements, because the iterator shared the
    // array, and a copy that sharing forces gets no more room than it needs.
    printf("\n  capacity after the loop: %d\n", list.capacity);

    // The iterator is gone after the loop, so the list owns its array again and an `append`
    // that fits writes in place.
    list.reserve(32);
    for (x in list)
    {
        if (x == 2)
            break;
    }
    list.append(7);
    printf("  capacity after a loop without a modification: %d\n", list.capacity);
}

// The iterator keeps the elements alive until the loop ends, and no longer.
[noinline]
void testGuards()
{
    ArrayList<Guard> list;
    for (int i = 1; i <= 3; i++)
        list.append(new Guard(i));

    for (guard in list)
    {
        if (guard.id == 1)
        {
            printf("  clear the list in the loop\n");
            list.clear();
        }
        printf("  visit %d, count: %d\n", guard.id, list.count);
    }
    printf("  after the loop\n");
}

// Prints the rows of a list of lists, with one loop inside another.
[noinline]
void testNested()
{
    ArrayList<ArrayList<int>> rows;
    for (int i = 0; i < 3; i++)
    {
        ArrayList<int> row;
        for (int j = 0; j <= i; j++)
            row.append(i * 10 + j);
        rows.append(row);
    }

    printf("  rows:");
    for (row in rows)
    {
        printf(" [");
        for (x in row)
            printf(" %d", x);
        printf(" ]");
    }
    printf("\n");
}

// Prints the number of objects that are alive, which is zero when the case released them all.
void endCase()
{
    printf("  live objects: %d\n", int(liveObjectCount()));
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("ints:\n");
    // CHECK-NEXT: ints:{{$}}
    testInts();
    // CHECK-NEXT:   elements: 1 4 16 25{{$}}
    // CHECK-NEXT:   sum: 55, first above 10: 16, first above 30: -1{{$}}
    endCase();
    // CHECK-NEXT:   live objects: 0{{$}}
    printf("modify during the loop:\n");
    // CHECK-NEXT: modify during the loop:{{$}}
    testModifyDuringLoop();
    // CHECK-NEXT:   visited: 1 2 3{{$}}
    // CHECK-NEXT:   list: 1 2 3 10 20 30{{$}}
    // CHECK-NEXT:   capacity after the loop: 8{{$}}
    // CHECK-NEXT:   capacity after a loop without a modification: 32{{$}}
    endCase();
    // CHECK-NEXT:   live objects: 0{{$}}
    printf("guards:\n");
    // CHECK-NEXT: guards:{{$}}
    testGuards();
    // CHECK-NEXT:   create 1{{$}}
    // CHECK-NEXT:   create 2{{$}}
    // CHECK-NEXT:   create 3{{$}}
    // CHECK-NEXT:   clear the list in the loop{{$}}
    // CHECK-NEXT:   visit 1, count: 0{{$}}
    // CHECK-NEXT:   visit 2, count: 0{{$}}
    // CHECK-NEXT:   visit 3, count: 0{{$}}
    // CHECK-NEXT:   destroy 1{{$}}
    // CHECK-NEXT:   destroy 2{{$}}
    // CHECK-NEXT:   destroy 3{{$}}
    // CHECK-NEXT:   after the loop{{$}}
    endCase();
    // CHECK-NEXT:   live objects: 0{{$}}
    printf("nested:\n");
    // CHECK-NEXT: nested:{{$}}
    testNested();
    // CHECK-NEXT:   rows: [ 0 ] [ 10 11 ] [ 20 21 22 ]{{$}}
    endCase();
    // CHECK-NEXT:   live objects: 0{{$}}
    return 0;
    // CHECK-NEXT: }
}
