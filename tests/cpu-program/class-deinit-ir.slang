//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=EXPAND):-target host-cpp -stage compute -entry computeMain -dump-ir-after expandAggregateOps
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks the instructions that the compiler produces for a class with a deinitializer: what
// its destroy function does, where a local variable is released, and how the release of an
// aggregate is expanded.
// `class-deinit.slang` checks the order of the events when the code runs.

class Guard
{
    int id;

    __init(int i)
    {
        id = i;
    }

    __deinit
    {
        printf("deinit %d\n", id);
    }
}

// The deinitializer is a member function of the class. Lowering makes the destroy function of
// the class set the object up for its deinitializer, call the deinitializer, and check that no
// reference to the object is left, before it frees the object.
//
// LOWER: [nameHint("Guard.$deinit")]
// LOWER-NEXT: func %[[DEINIT:[0-9a-zA-Z_]+]]{{.*}}: Func(Void, %Guard)
// LOWER: nameHint("Guard.$destroy")
// LOWER: beginDeinit(%[[THIS:[0-9a-zA-Z_]+]])
// LOWER-NEXT: call %[[DEINIT]](%[[THIS]])
// LOWER-NEXT: endDeinit(%[[THIS]])
// LOWER-NEXT: freeObject(%[[THIS]])

// The ownership pass adds nothing to this destroy function, because no field of a `Guard`
// holds a reference.
//
// IR: nameHint("Guard.$destroy")
// IR: beginDeinit(%[[THIS:[0-9a-zA-Z_]+]])
// IR-NEXT: call %{{.*}}deinit(%[[THIS]])
// IR-NEXT: endDeinit(%[[THIS]])
// IR-NEXT: freeObject(%[[THIS]])
//
// The generated C++ passes the name of the class for the error message.
//
// CPP: slang_beginDeinit([[THIS:[A-Za-z_0-9]+]]);
// CPP: Guard_x24deinit_{{[0-9]+}}([[THIS]]);
// CPP: slang_endDeinit([[THIS]], "Guard");
// CPP: slang_freeObject([[THIS]]);

[noinline]
void work()
{
    printf("work\n");
}

// Lowering marks the value of a local variable that holds a class reference at the end of
// the scope of the variable. The ownership pass releases the value there, and removes the
// marker.
//
// LOWER-LABEL: nameHint("holdGuard")
// LOWER: [[GUARD:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// LOWER-NEXT: call %work()
// LOWER-NEXT: keepAliveUntilHere([[GUARD]])
//
// IR-LABEL: nameHint("holdGuard")
// IR: [[GUARD:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// IR-NEXT: call %work()
// IR-NEXT: release([[GUARD]])
// IR-NOT: keepAliveUntilHere
[noinline]
void holdGuard()
{
    let guard = new Guard(1);
    work();
}

class Plain
{
    int id;

    __init(int i)
    {
        id = i;
    }
}

// The destroy function of a class without a deinitializer only frees the object.
//
// LOWER: nameHint("Plain.$destroy")
// LOWER-NOT: beginDeinit
// LOWER: freeObject(
//
// IR: nameHint("Plain.$destroy")
// IR-NOT: beginDeinit
// IR: freeObject(

// Destroying a `Plain` runs no code of the program, so nothing can tell when it happens,
// and the object is released after its last use.
//
// IR-LABEL: nameHint("holdPlain")
// IR: [[PLAIN:%[0-9a-zA-Z_]+]]{{.*}}: %Plain{{.*}}= call
// IR-NEXT: release([[PLAIN]])
// IR-NEXT: call %work()
[noinline]
void holdPlain()
{
    let plain = new Plain(1);
    work();
}

class Owner
{
    Guard first;
    Plain plain;
    Guard second;

    __init()
    {
        first = new Guard(1);
        plain = new Plain(2);
        second = new Guard(3);
    }
}

// The destroy function releases the fields from the last to the first.
//
// IR: nameHint("Owner.$destroy")
// IR: get_field_addr(%{{.*}}, %second)
// IR: release(
// IR: get_field_addr(%{{.*}}, %plain)
// IR: release(
// IR: get_field_addr(%{{.*}}, %first)
// IR: release(
// IR-NEXT: freeObject(

// `Owner` declares no deinitializer, but destroying one destroys the `Guard` objects in its
// fields, so a variable that refers to an `Owner` holds it to the end of the scope.
//
// IR-LABEL: nameHint("holdOwner")
// IR: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}: %Owner{{.*}}= call
// IR-NEXT: call %work()
// IR-NEXT: release([[OWNER]])
[noinline]
void holdOwner()
{
    let owner = new Owner();
    work();
}

struct Pair
{
    Guard first;
    Guard second;
}

// An assignment marks the value that the variable held, after the new value is computed.
//
// LOWER-LABEL: nameHint("assignGuard")
// LOWER: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// LOWER: [[NEW:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// LOWER-NEXT: keepAliveUntilHere([[OLD]])
// LOWER-NEXT: call %work()
// LOWER-NEXT: keepAliveUntilHere([[NEW]])
//
// IR-LABEL: nameHint("assignGuard")
// IR: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// IR: [[NEW:%[0-9a-zA-Z_]+]]{{.*}}: %Guard{{.*}}= call
// IR-NEXT: release([[OLD]])
// IR-NEXT: call %work()
// IR-NEXT: release([[NEW]])
[noinline]
void assignGuard()
{
    var guard = new Guard(1);
    guard = new Guard(2);
    work();
}

// The release of a struct is expanded into a release of each reference, the last field first.
//
// EXPAND-LABEL: nameHint("holdPair")
// EXPAND: call %work()
// EXPAND-NEXT: [[SECOND:%[0-9a-zA-Z_]+]]{{.*}}= get_field(%{{.*}}, %second
// EXPAND-NEXT: release([[SECOND]])
// EXPAND-NEXT: [[FIRST:%[0-9a-zA-Z_]+]]{{.*}}= get_field(%{{.*}}, %first
// EXPAND-NEXT: release([[FIRST]])
[noinline]
void holdPair(Guard a, Guard b)
{
    let pair = Pair(a, b);
    work();
}

// The elements of an array are released by a generated function whose loop starts at the
// last element.
//
// EXPAND-LABEL: nameHint("holdList")
// EXPAND: call %work()
// EXPAND-NEXT: call %{{.*}}releaseArrayElements(
//
// EXPAND-LABEL: nameHint("_releaseArrayElements")
// EXPAND: [[INDEX:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= sub(1 : Int, %{{.*}})
// EXPAND-NEXT: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}= getElement(%{{.*}}, [[INDEX]])
// EXPAND-NEXT: release([[ELEMENT]])
[noinline]
void holdList(Guard a, Guard b)
{
    Guard list[2] = { a, b };
    work();
}

static int gCounter = 0;

// A release that can run a deinitializer stays in front of the instructions that follow it.
// Here each branch reads `gCounter` after it releases the object that the variable held, and
// the deinitializer of that object may have changed the counter. The folding pass moves a
// release that runs no code of the program past such a read, into the block where the branches
// join; `class-reference-counting-ir.slang` checks that.
//
// IR-LABEL: nameHint("readAfterAssignment")
// IR: release(
// IR-NEXT: {{.*}}= load(%gCounter)
// IR: release(
// IR-NEXT: {{.*}}= load(%gCounter)
[noinline]
int readAfterAssignment(bool first)
{
    var guard = new Guard(0);
    int result = 0;
    if (first)
    {
        guard = new Guard(1);
        result = gCounter;
    }
    else
    {
        guard = new Guard(2);
        result = gCounter;
    }
    return result;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    holdGuard();
    holdPlain();
    holdOwner();
    assignGuard();
    let a = new Guard(1);
    let b = new Guard(2);
    holdPair(a, b);
    holdList(a, b);
    readAfterAssignment(true);
}
