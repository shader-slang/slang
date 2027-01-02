//TEST:EXECUTABLE(filecheck=CHECK):

// Checks what a program does with the objects that its global variables refer to. A global
// variable holds its reference until it is assigned, and the program does not release it when
// it ends: an object that a global variable still refers to then is not destroyed, and its
// `__deinit` does not run. A program that needs such an object destroyed assigns the variable
// before it ends.
//
// The same holds for a shared library and for host-callable code, which release nothing when
// they are unloaded: the unit tests `globalVariableShutdown*` check a library whose host calls
// a function of the library that assigns the variables before the unload.

class Loud
{
    int id;
    __init(int i) { id = i; }
    __deinit { printf("deinit %d\n", id); }
}

static Loud gKept = new Loud(1);
static Optional<Loud> gCleared = new Loud(2);
static Loud gReplaced = new Loud(3);

struct Registry
{
    static Loud sShared = new Loud(6);
}

int getLocalStaticId()
{
    static Loud sLocal = new Loud(7);
    return sLocal.id;
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    Loud local = new Loud(4);
    printf("ids: %d %d %d %d\n", gKept.id, gCleared.value.id, gReplaced.id, local.id);
    // CHECK-NEXT: ids: 1 2 3 4
    printf("static members: %d %d\n", Registry.sShared.id, getLocalStaticId());
    // CHECK-NEXT: static members: 6 7

    // An assignment releases the object that the variable referred to.
    gCleared = none;
    // CHECK-NEXT: deinit 2
    gReplaced = new Loud(5);
    // CHECK-NEXT: deinit 3

    printf("end of main\n");
    // CHECK-NEXT: end of main

    // The local variable is released when `main` returns. The objects 1, 5, 6 and 7, which
    // global variables still refer to, are not destroyed when the program ends.
    return 0;
    // CHECK-NEXT: deinit 4
    // CHECK-NEXT: }
}
