//TEST:EXECUTABLE:

// Checks the order in which the bodies of `defer` statements run, and in which local variables
// of a class type are released, in functions that have many of them and leave their scopes in
// different places. Every case prints what it does on one line, so the expected output is the
// order of the events.
//
// The pass that lowers `defer` looks for the exits of the code behind each `defer` of a
// function, and a local variable of a class type is a `defer` to it. For a `defer` that is not
// the last one of its scope, the pass starts from the exits that it found for the `defer` behind
// it, and it keeps its control flow analysis for as long as the bodies it copies are single
// blocks. The cases cover the shapes for which that matters: many `defer`s in one scope with
// exits between them, bodies with control flow between bodies of one statement, nested scopes,
// loops, `switch`, errors, and `defer`s inside the body of a `defer`.

// ## `defer` statements

// A `return` runs the bodies of the `defer`s that were reached before it, the last one first.
int earlyReturns(int stop)
{
    defer printf(" 0");
    defer printf(" 1");
    if (stop == 0)
        return 100;
    defer printf(" 2");
    if (stop == 1)
        return 101;
    defer printf(" 3");
    defer printf(" 4");
    defer printf(" 5");
    if (stop == 2)
        return 102;
    defer printf(" 6");
    if (stop == 3)
        return 103;
    if (stop == 4)
        return 104;
    defer printf(" 7");
    defer printf(" 8");
    if (stop == 5)
        return 105;
    defer printf(" 9");
    defer printf(" 10");
    defer printf(" 11");
    defer printf(" 12");
    if (stop == 6)
        return 106;
    defer printf(" 13");
    defer printf(" 14");
    if (stop == 7)
        return 107;
    defer printf(" 15");
    return 108;
}

// A body with control flow of its own runs between the bodies of one statement in the same
// order as any other body.
int mixedBodies(int stop, int count)
{
    defer printf(" a");
    defer
    {
        if (count > 1)
            printf(" b-many");
        else
            printf(" b-few");
    }
    if (stop == 0)
        return 200;
    defer printf(" c");
    defer
    {
        for (int i = 0; i < count; i++)
        {
            if (i == 1)
                continue;
            printf(" d%d", i);
        }
    }
    defer printf(" e");
    if (stop == 1)
        return 201;
    defer
    {
        int i = 0;
        while (i < count)
        {
            printf(" f%d", i);
            i++;
            if (i == 2)
                break;
        }
    }
    if (stop == 2)
        return 202;
    defer printf(" g");
    return 203;
}

// A `return` in a nested scope runs the `defer`s of every scope it leaves, the innermost scope
// first. Reaching the end of a scope runs the `defer`s of that scope only.
int nestedScopes(int stop)
{
    defer printf(" outer1");
    {
        defer printf(" middle1");
        if (stop == 0)
            return 300;
        defer printf(" middle2");
        {
            defer printf(" inner1");
            if (stop == 1)
                return 301;
            defer printf(" inner2");
            printf(" work");
        }
        if (stop == 2)
            return 302;
        defer printf(" middle3");
    }
    printf(" between");
    defer printf(" outer2");
    if (stop == 3)
        return 303;
    {
        defer printf(" last");
    }
    return 304;
}

// `continue` and `break` run the `defer`s of the iteration that were reached. A `return` in the
// loop also runs the `defer`s outside the loop that were reached.
int loops(int count, int skip, int stop, int leave)
{
    defer printf(" end");
    for (int i = 0; i < count; i++)
    {
        defer printf(" a%d", i);
        if (i == skip)
            continue;
        defer printf(" b%d", i);
        if (i == stop)
            break;
        defer printf(" c%d", i);
        if (i == leave)
            return 400 + i;
        printf(" body%d", i);
    }
    defer printf(" after");
    return 499;
}

// The `defer`s of an inner loop run in each of its iterations, inside the iteration of the
// outer loop that they belong to.
int nestedLoops(int stop)
{
    defer printf(" end");
    for (int i = 0; i < 2; i++)
    {
        defer printf(" o%d", i);
        for (int j = 0; j < 3; j++)
        {
            defer printf(" i%d%d", i, j);
            if (j == 1)
                continue;
            defer printf(" w%d%d", i, j);
            if (i * 10 + j == stop)
                return 500;
        }
        defer printf(" p%d", i);
    }
    return 501;
}

// A `defer` inside the body of a `defer` runs when that body ends.
int nestedDefers(int stop)
{
    defer
    {
        defer printf(" a3");
        defer printf(" a2");
        printf(" a1");
    }
    if (stop == 0)
        return 600;
    defer
    {
        defer printf(" b3");
        {
            defer printf(" b2");
            printf(" b1");
        }
        if (stop == 1)
            printf(" b-stop");
    }
    defer printf(" c");
    return 601;
}

// Each case of a `switch` is a scope.
int switchCases(int which)
{
    defer printf(" end");
    switch (which)
    {
    case 0:
        defer printf(" zero2");
        defer printf(" zero1");
        break;
    case 1:
        {
            defer printf(" one");
            if (which == 1)
                return 700;
        }
        break;
    default:
        defer printf(" other");
        printf(" default");
        break;
    }
    defer printf(" after");
    return 701;
}

// ## Local variables of a class type

// Prints `+id` when it is created and `-id` when it is released, so that the output shows the
// order in which the variables of a function are released.
class Guard
{
    int id;

    __init(int i)
    {
        id = i;
        printf(" +%d", id);
    }

    __deinit
    {
        printf(" -%d", id);
    }
}

// An exit releases the variables that were declared before it, the last one first, between the
// bodies of the `defer`s that were reached.
[noinline]
int manyLocals(int stop)
{
    let g0 = new Guard(0);
    let g1 = new Guard(1);
    if (stop == 0)
        return 800;
    let g2 = new Guard(2);
    defer printf(" d1");
    let g3 = new Guard(3);
    if (stop == 1)
        return 801;
    let g4 = new Guard(4);
    let g5 = new Guard(5);
    defer
    {
        if (stop == 2)
            printf(" d2-stop");
        else
            printf(" d2");
    }
    let g6 = new Guard(6);
    if (stop == 2)
        return 802;
    let g7 = new Guard(7);
    let g8 = new Guard(8);
    let g9 = new Guard(9);
    if (stop == 3)
        return 803;
    let g10 = new Guard(10);
    return 804;
}

// The variables of an iteration and of a nested block are released when `continue`, `break`,
// `return` or the end of the block leaves it.
[noinline]
int localsInLoops(int count, int skip, int stop, int leave)
{
    let outer = new Guard(100);
    for (int i = 0; i < count; i++)
    {
        let a = new Guard(i * 10 + 1);
        if (i == skip)
            continue;
        let b = new Guard(i * 10 + 2);
        defer printf(" d%d", i);
        if (i == stop)
            break;
        {
            let c = new Guard(i * 10 + 3);
            if (i == leave)
                return 900 + i;
            let d = new Guard(i * 10 + 4);
        }
        let e = new Guard(i * 10 + 5);
    }
    let last = new Guard(200);
    return 999;
}

// A variable in the body of a `defer` is released when that body ends.
[noinline]
int localsInDeferBody(int stop)
{
    let a = new Guard(1);
    defer
    {
        let b = new Guard(2);
        printf(" body");
    }
    if (stop == 0)
        return 1000;
    let c = new Guard(3);
    return 1001;
}

// The error that `localsAndErrors` throws to leave its scopes.
enum Failure
{
    Bad
}

// An error that leaves a function releases the variables of every scope it leaves.
[noinline]
int localsAndErrors(int stop) throws Failure
{
    let a = new Guard(1);
    defer printf(" d1");
    if (stop == 0)
        throw Failure.Bad;
    let b = new Guard(2);
    {
        let c = new Guard(3);
        if (stop == 1)
            throw Failure.Bad;
    }
    let d = new Guard(4);
    return 1100;
}

export __extern_cpp int main()
{
    for (int stop = 0; stop <= 8; stop++)
    {
        printf("earlyReturns %d:", stop);
        int result = earlyReturns(stop);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 3; stop++)
    {
        printf("mixedBodies %d:", stop);
        int result = mixedBodies(stop, 3);
        printf(" -> %d\n", result);
    }
    {
        printf("mixedBodies few:");
        int result = mixedBodies(3, 1);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 4; stop++)
    {
        printf("nestedScopes %d:", stop);
        int result = nestedScopes(stop);
        printf(" -> %d\n", result);
    }
    {
        printf("loops all:");
        int result = loops(3, -1, -1, -1);
        printf(" -> %d\n", result);
        printf("loops skip and stop:");
        result = loops(5, 1, 3, -1);
        printf(" -> %d\n", result);
        printf("loops leave:");
        result = loops(5, -1, -1, 1);
        printf(" -> %d\n", result);
    }
    {
        printf("nestedLoops all:");
        int result = nestedLoops(-1);
        printf(" -> %d\n", result);
        printf("nestedLoops leave:");
        result = nestedLoops(12);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 2; stop++)
    {
        printf("nestedDefers %d:", stop);
        int result = nestedDefers(stop);
        printf(" -> %d\n", result);
    }
    for (int which = 0; which <= 2; which++)
    {
        printf("switchCases %d:", which);
        int result = switchCases(which);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 4; stop++)
    {
        printf("manyLocals %d:", stop);
        int result = manyLocals(stop);
        printf(" -> %d\n", result);
    }
    {
        printf("localsInLoops skip and stop:");
        int result = localsInLoops(4, 1, 3, -1);
        printf(" -> %d\n", result);
        printf("localsInLoops leave:");
        result = localsInLoops(3, -1, -1, 1);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 1; stop++)
    {
        printf("localsInDeferBody %d:", stop);
        int result = localsInDeferBody(stop);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 2; stop++)
    {
        printf("localsAndErrors %d:", stop);
        do
        {
            int result = try localsAndErrors(stop);
            printf(" -> %d\n", result);
        }
        catch (e: Failure)
        {
            printf(" -> error\n");
        }
    }
    return 0;
}
