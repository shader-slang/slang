//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=REF):-target host-cpp -stage compute -entry computeMain -dump-ir-after removeUnobservableKeepAliveMarkers
//TEST:SIMPLE(filecheck=VALUE):-target host-cpp -stage compute -entry computeMain -dump-ir-after removeUnobservableKeepAliveMarkers

// Checks the instructions that the compiler produces for a class with a deinitializer: what
// its destroy function does, and where a local variable is released.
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
// LOWER-NEXT: func %[[DEINIT:[0-9a-zA-Z_]+]]{{.*}}: Func(Void, ClassRef(%Guard))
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
// LOWER: [[GUARD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: call %work()
// LOWER-NEXT: keepAliveUntilHere([[GUARD]])
//
// IR-LABEL: nameHint("holdGuard")
// IR: [[GUARD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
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
// IR: [[PLAIN:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Plain){{.*}}= call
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

// The destroy function releases the fields in the order of their declarations.
//
// IR: nameHint("Owner.$destroy")
// IR: get_field_addr(%{{.*}}, %first)
// IR: release(
// IR: get_field_addr(%{{.*}}, %plain)
// IR: release(
// IR: get_field_addr(%{{.*}}, %second)
// IR: release(
// IR-NEXT: freeObject(

// `Owner` declares no deinitializer, but destroying one destroys the `Guard` objects in its
// fields, so a variable that refers to an `Owner` holds it to the end of the scope.
//
// IR-LABEL: nameHint("holdOwner")
// IR: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Owner){{.*}}= call
// IR-NEXT: call %work()
// IR-NEXT: release([[OWNER]])
[noinline]
void holdOwner()
{
    let owner = new Owner();
    work();
}

// An assignment marks the value that the variable held, after the new value is computed.
//
// LOWER-LABEL: nameHint("assignGuard")
// LOWER: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER: [[NEW:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: keepAliveUntilHere([[OLD]])
// LOWER-NEXT: call %work()
// LOWER-NEXT: keepAliveUntilHere([[NEW]])
//
// IR-LABEL: nameHint("assignGuard")
// IR: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// IR: [[NEW:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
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

interface IMaker
{
    associatedtype Product;
    Product make();
}

struct GuardMaker : IMaker
{
    int id;

    typealias Product = Guard;

    Guard make()
    {
        return new Guard(id);
    }
}

struct IntMaker : IMaker
{
    int value;

    typealias Product = int;

    int make()
    {
        return value;
    }
}

// The type of `product` depends on the generic parameter, so lowering cannot tell whether the
// variable holds a class reference, and marks it as well.
//
// LOWER-LABEL: nameHint("holdProduct")
// LOWER: [[PRODUCT:%[0-9a-zA-Z_]+]]{{.*}}= call
// LOWER-NEXT: call %work()
// LOWER-NEXT: keepAliveUntilHere([[PRODUCT]])
//
// Once the function is specialized, the marker stays where the product is a `Guard`, and is
// removed where the product is an `int`. The two specializations have separate checks because
// their order in the module is arbitrary.
//
// REF: func %{{.*}}: Func(Void, %GuardMaker)
// REF: [[PRODUCT:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// REF-NEXT: call %work()
// REF-NEXT: keepAliveUntilHere([[PRODUCT]])
//
// VALUE: func %{{.*}}: Func(Void, %IntMaker)
// VALUE: {{.*}}: Int{{.*}}= call
// VALUE-NEXT: call %work()
// VALUE-NEXT: return_val
[noinline]
void holdProduct<M : IMaker>(M maker)
{
    let product = maker.make();
    work();
}

[noinline]
Guard makeGuard()
{
    return new Guard(6);
}

[noinline]
void useId(int id)
{
    printf("id %d\n", id);
}

// The result of a call that no variable holds is a temporary. Lowering marks it where the full
// expression ends, here behind the call of `useId`, although the read of `id` is its last use.
//
// LOWER-LABEL: nameHint("useTemporary")
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER: call %useId(
// LOWER-NEXT: keepAliveUntilHere([[TEMP]])
//
// IR-LABEL: nameHint("useTemporary")
// IR: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// IR: call %useId(
// IR-NEXT: release([[TEMP]])
[noinline]
void useTemporary()
{
    useId(makeGuard().id);
}

// A temporary of an operand that is evaluated conditionally is marked where the operand ends,
// in the block of the operand, which is in front of the call of `useId`.
//
// LOWER-LABEL: nameHint("useConditionalTemporary")
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER: keepAliveUntilHere([[TEMP]])
// LOWER-NEXT: unconditionalBranch(
// LOWER: call %useId(
// LOWER-NOT: keepAliveUntilHere
// LOWER: return_val
[noinline]
void useConditionalTemporary(bool flag)
{
    useId(flag ? makeGuard().id : 0);
}

// The value of `?:` takes over the result of the call, and the caller takes over the value of
// `?:`, so no temporary is left to mark.
//
// LOWER-LABEL: nameHint("pickGuard")
// LOWER-NOT: keepAliveUntilHere
// LOWER: return_val
[noinline]
Guard pickGuard(bool flag, Guard other)
{
    return flag ? makeGuard() : other;
}

struct GuardList
{
    __subscript(int index) -> Guard
    {
        get { return new Guard(index); }
    }
}

// A subscript is a call expression that lowers to a call of its getter. The result is one
// temporary, with one marker.
//
// LOWER-LABEL: nameHint("useElement")
// LOWER: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER: call %useId(
// LOWER-NEXT: keepAliveUntilHere([[ELEMENT]])
// LOWER-NEXT: return_val
[noinline]
void useElement(GuardList list)
{
    useId(list[2].id);
}

[noinline]
T identity<T>(T value)
{
    return value;
}

void consume<each T>(expand each T values)
{
}

// The pattern of `expand` is evaluated once for each element of the pack, and a temporary of
// the pattern is marked where its element has been computed. The element takes over the result
// of the outer call.
//
// LOWER-LABEL: nameHint("forwardEach")
// LOWER: [[INNER:%[0-9a-zA-Z_]+]]{{.*}}= call
// LOWER: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}= call
// LOWER-NEXT: keepAliveUntilHere([[INNER]])
// LOWER-NEXT: yield([[ELEMENT]])
[noinline]
void forwardEach<each T>(expand each T values)
{
    consume(expand identity(identity(each values)));
}

static bool gEnabled = true;

// The initial value of a global variable is a full expression as well. The ownership pass
// handles the initializer like the body of a function that returns the initial value, so the
// temporary of the operand of `&&` is released where the operand has been evaluated.
//
// LOWER-LABEL: nameHint("gHasGuard")
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER: keepAliveUntilHere([[TEMP]])
// LOWER-NEXT: unconditionalBranch(
//
// IR-LABEL: nameHint("gHasGuard")
// IR: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// IR: release([[TEMP]])
// IR-NEXT: unconditionalBranch(
static bool gHasGuard = gEnabled && makeGuard().id == 6;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    holdGuard();
    holdPlain();
    holdOwner();
    assignGuard();
    readAfterAssignment(true);

    GuardMaker guardMaker;
    guardMaker.id = 4;
    holdProduct(guardMaker);
    IntMaker intMaker;
    intMaker.value = 5;
    holdProduct(intMaker);

    useTemporary();
    useConditionalTemporary(true);
    let picked = pickGuard(false, makeGuard());
    GuardList list;
    useElement(list);
    forwardEach(1, 2.0f);
    if (gHasGuard)
        useId(0);
}
