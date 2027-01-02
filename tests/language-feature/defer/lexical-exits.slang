//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that the body of a `defer` runs at every place where control leaves the scope of the
// statement, before the code that control goes to. Every case prints what it does on one line,
// so the expected output is the order of the events.
//
// The pass that lowers `defer` finds those places from the structured control flow of the
// function: a branch to a block that a `loop`, `ifElse` or `switch` instruction references, such
// as the target of `break` or `continue`, leaves the scopes that were entered after that
// instruction. The cases are the shapes where a scope ends somewhere else than at its closing
// brace: loops without a condition, `continue`, `break` with a label, the cases of a `switch`,
// errors that a `catch` handles, and code that control never reaches.

// ## Loops

// A `break` runs the `defer`s of the iteration before the code after the loop, also when the
// loop has no condition and `break` is the only way out of it.
int breakFromEndlessLoop(int stop)
{
    defer printf(" end");
    for (int i = 0;; i++)
    {
        defer printf(" a%d", i);
        if (i == stop)
            break;
        defer printf(" b%d", i);
    }
    printf(" after");
    return 100;
}

// Every statement that leaves a loop whose body never reaches its end runs the `defer`s that
// were reached.
int loopThatAlwaysLeaves(int how)
{
    defer printf(" end");
    for (;;)
    {
        defer printf(" a");
        if (how == 0)
            return 200;
        defer printf(" b");
        break;
    }
    printf(" after");
    return 201;
}

// Prints `test<i>` and returns whether `i` is below `count`. As the condition of a loop, it
// shows in the output when the loop evaluates its condition.
bool below(int i, int count)
{
    printf(" test%d", i);
    return i < count;
}

// `continue` runs the `defer`s of the iteration before the condition of a `while` or `do` loop
// is evaluated again.
int continueInLoops(int count)
{
    int i = 0;
    while (below(i, count))
    {
        int current = i++;
        defer printf(" w%d", current);
        if (current == 0)
            continue;
        printf(" body%d", current);
    }
    int j = 0;
    do
    {
        int current = j++;
        defer printf(" d%d", current);
        if (current == 0)
            continue;
        printf(" body%d", current);
    } while (below(j, count));
    return 300;
}

// A `break` with a label runs the `defer`s of every loop that it leaves, the innermost loop
// first.
int breakWithLabel(int stop)
{
    defer printf(" end");
outer:
    for (int i = 0; i < 2; i++)
    {
        defer printf(" o%d", i);
        for (int j = 0; j < 2; j++)
        {
            defer printf(" i%d%d", i, j);
            if (i * 10 + j == stop)
                break outer;
            printf(" body%d%d", i, j);
        }
        printf(" between%d", i);
    }
    printf(" after");
    return 400;
}

// Both branches of an `if` leave the iteration, so no code reaches the statements after the
// `if`.
int bothBranchesLeave(int which)
{
    defer printf(" end");
    for (int i = 0; i < 2; i++)
    {
        defer printf(" a%d", i);
        if (which == i)
        {
            defer printf(" then");
            continue;
        }
        else
        {
            defer printf(" else");
            if (i == 1)
                return 500;
            break;
        }
        defer printf(" never");
    }
    return 501;
}

// The exits of a loop in the body of a `defer` run the `defer`s of that loop.
int exitsInDeferBody(int stop)
{
    defer
    {
        for (int i = 0;; i++)
        {
            defer printf(" i%d", i);
            if (i == stop)
                break;
            if (i == 0)
                continue;
            printf(" body%d", i);
        }
        printf(" after-loop");
    }
    printf(" start");
    return 600;
}

// ## `switch`

// A `defer` in a case of a `switch` runs when control leaves the case, whether the case has
// braces or not, and whether `break`, `continue` or `return` leaves it.
int switchExits(int which)
{
    defer printf(" end");
    for (int i = 0; i < 2; i++)
    {
        defer printf(" iter%d", i);
        switch (which)
        {
        case 0:
            defer printf(" zero");
            if (i == 0)
                break;
            printf(" zero-second");
            break;
        case 1:
            defer printf(" one");
            if (i == 0)
                continue;
            return 700;
        default:
            {
                defer printf(" other");
                if (i == 1)
                    break;
                printf(" default");
            }
            break;
        }
        printf(" behind-switch");
    }
    return 701;
}

// ## Errors

// The error that the cases below throw and catch.
enum Failure
{
    Bad
}

// Throws `Failure.Bad` when `doFail` is true.
void fail(bool doFail) throws Failure
{
    if (doFail)
        throw Failure.Bad;
}

// An error that leaves the body of a `do` runs the `defer`s of the body before the handler.
int doCatch(bool doFail)
{
    defer printf(" end");
    do
    {
        defer printf(" body1");
        try fail(doFail);
        defer printf(" body2");
        printf(" not-thrown");
    }
    catch (e: Failure)
    {
        defer printf(" handler");
        printf(" caught");
    }
    printf(" after");
    return 800;
}

// A handler without a parameter takes every error, so the call that fails branches to the
// handler on one side of a conditional branch. The deferred code of that exit runs on that
// side only, before the handler; without an error it runs at the end of the body.
int doCatchAll(bool doFail, int count)
{
    do
    {
        defer
        {
            for (int i = 0; i < count; i++)
                printf(" body%d", i);
        }
        defer printf(" first");
        try fail(doFail);
        printf(" not-thrown");
    }
    catch
    {
        printf(" caught");
    }
    return 900;
}

// A `throw` in the body of a `do` runs the `defer`s of every scope of the body that it leaves.
int throwInBody(int stop)
{
    do
    {
        defer printf(" a");
        if (stop == 0)
            throw Failure.Bad;
        {
            defer printf(" b");
            if (stop == 1)
                throw Failure.Bad;
        }
        printf(" not-thrown");
    }
    catch (e: Failure)
    {
        printf(" caught");
    }
    return 1000;
}

// An error in a loop in the body of a `do` leaves the iteration and the body.
int errorInLoop(int stop)
{
    defer printf(" end");
    do
    {
        defer printf(" body");
        for (int i = 0; i < 3; i++)
        {
            defer printf(" i%d", i);
            try fail(i == stop);
        }
        printf(" not-thrown");
    }
    catch (e: Failure)
    {
        printf(" caught");
    }
    return 1100;
}

// ## Code that control never reaches

// A `defer` after a statement that always leaves its scope never runs.
int unreachableDefers(int stop)
{
    defer printf(" a");
    if (stop == 0)
    {
        defer printf(" b");
        return 1200;
        defer printf(" never1");
    }
    for (;;)
    {
        defer printf(" c");
        break;
        defer printf(" never2");
    }
    return 1201;
    defer printf(" never3");
}

// ## Local variables of a class type

// Prints `+id` when it is created and `-id` when it is released.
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

// The variable of an iteration is released when `break` leaves a loop without a condition.
[noinline]
int localsInEndlessLoop(int stop)
{
    let outer = new Guard(100);
    for (int i = 0;; i++)
    {
        let a = new Guard(i);
        if (i == stop)
            break;
    }
    printf(" after");
    return 1300;
}

export __extern_cpp int main()
{
    for (int stop = 0; stop <= 2; stop++)
    {
        printf("breakFromEndlessLoop %d:", stop);
        int result = breakFromEndlessLoop(stop);
        printf(" -> %d\n", result);
    }
    for (int how = 0; how <= 1; how++)
    {
        printf("loopThatAlwaysLeaves %d:", how);
        int result = loopThatAlwaysLeaves(how);
        printf(" -> %d\n", result);
    }
    {
        printf("continueInLoops:");
        int result = continueInLoops(2);
        printf(" -> %d\n", result);
    }
    {
        printf("breakWithLabel inner:");
        int result = breakWithLabel(1);
        printf(" -> %d\n", result);
        printf("breakWithLabel none:");
        result = breakWithLabel(-1);
        printf(" -> %d\n", result);
    }
    for (int which = 0; which <= 1; which++)
    {
        printf("bothBranchesLeave %d:", which);
        int result = bothBranchesLeave(which);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 2; stop++)
    {
        printf("exitsInDeferBody %d:", stop);
        int result = exitsInDeferBody(stop);
        printf(" -> %d\n", result);
    }
    for (int which = 0; which <= 2; which++)
    {
        printf("switchExits %d:", which);
        int result = switchExits(which);
        printf(" -> %d\n", result);
    }
    for (int doFail = 0; doFail <= 1; doFail++)
    {
        printf("doCatch %d:", doFail);
        int result = doCatch(doFail != 0);
        printf(" -> %d\n", result);
    }
    for (int doFail = 0; doFail <= 1; doFail++)
    {
        printf("doCatchAll %d:", doFail);
        int result = doCatchAll(doFail != 0, 2);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 2; stop++)
    {
        printf("throwInBody %d:", stop);
        int result = throwInBody(stop);
        printf(" -> %d\n", result);
    }
    {
        printf("errorInLoop thrown:");
        int result = errorInLoop(1);
        printf(" -> %d\n", result);
        printf("errorInLoop not thrown:");
        result = errorInLoop(-1);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 1; stop++)
    {
        printf("unreachableDefers %d:", stop);
        int result = unreachableDefers(stop);
        printf(" -> %d\n", result);
    }
    for (int stop = 0; stop <= 1; stop++)
    {
        printf("localsInEndlessLoop %d:", stop);
        int result = localsInEndlessLoop(stop);
        printf(" -> %d\n", result);
    }
    return 0;
}
