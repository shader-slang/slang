//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// The `for`-`in` loop is part of Slang 202c.
#language slang 202c

// Checks the loop `for (x in list)` over an `ArrayList<T>`: the loop visits the elements in the
// order of their indices, and it gives up the array of the list when it ends. `main` prints the
// number of objects that are still alive after each case, which must be zero.

import slang.collections;

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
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

// The loop shares the array of the list while it runs, and no longer: after a loop that
// `break` ends, the list owns its array again, so an `append` that fits writes in place and
// the capacity stays what `reserve` made it.
[noinline]
void testAfterLoop()
{
    ArrayList<int> list;
    list.reserve(32);
    for (int i = 1; i <= 3; i++)
        list.append(i);

    for (x in list)
    {
        if (x == 2)
            break;
    }
    list.append(7);
    printf("  capacity after the loop: %d\n", list.capacity);
}

// The loop keeps no element alive after it ends: `clear` after the loop destroys the objects.
[noinline]
void testGuards()
{
    ArrayList<Guard> list;
    for (int i = 1; i <= 3; i++)
        list.append(new Guard(i));

    for (guard in list)
        printf("  visit %d\n", guard.id);
    printf("  after the loop\n");
    list.clear();
    printf("  after clear\n");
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
    printf("after the loop:\n");
    // CHECK-NEXT: after the loop:{{$}}
    testAfterLoop();
    // CHECK-NEXT:   capacity after the loop: 32{{$}}
    endCase();
    // CHECK-NEXT:   live objects: 0{{$}}
    printf("guards:\n");
    // CHECK-NEXT: guards:{{$}}
    testGuards();
    // CHECK-NEXT:   create 1{{$}}
    // CHECK-NEXT:   create 2{{$}}
    // CHECK-NEXT:   create 3{{$}}
    // CHECK-NEXT:   visit 1{{$}}
    // CHECK-NEXT:   visit 2{{$}}
    // CHECK-NEXT:   visit 3{{$}}
    // CHECK-NEXT:   after the loop{{$}}
    // CHECK-NEXT:   destroy 1{{$}}
    // CHECK-NEXT:   destroy 2{{$}}
    // CHECK-NEXT:   destroy 3{{$}}
    // CHECK-NEXT:   after clear{{$}}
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
