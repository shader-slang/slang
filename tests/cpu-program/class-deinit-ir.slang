//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=REF):-target host-cpp -stage compute -entry computeMain -dump-ir-after removeUnobservableKeepAliveMarkers
//TEST:SIMPLE(filecheck=VALUE):-target host-cpp -stage compute -entry computeMain -dump-ir-after removeUnobservableKeepAliveMarkers
//TEST:SIMPLE(filecheck=TEMPS):-target host-cpp -stage compute -entry computeMain -dump-ir-after materializeTempScopes
//TEST:SIMPLE(filecheck=PACK):-target host-cpp -stage compute -entry computeMain -dump-ir-after materializeTempScopes
//TEST:SIMPLE(filecheck=SCALARS):-target host-cpp -stage compute -entry computeMain -dump-ir-after materializeTempScopes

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

[noinline]
void clearGuard(inout Optional<Guard> slot)
{
    slot = none;
}

[noinline]
void clearPlain(inout Optional<Plain> slot)
{
    slot = none;
}

// A store releases the value that it overwrites, and the ownership pass makes that release an
// instruction only after the optimization passes have run. `clearGuard` runs a deinitializer
// that way, which may change the counter, so its caller reads `gCounter` again after the call.
// `class-deinit-store-side-effect.slang` checks what such stores do when the code runs.
//
// IR-LABEL: nameHint("readAfterClearGuard")
// IR: call %clearGuard(
// IR: {{.*}}= load(%gCounter)
// IR: return_val(
[noinline]
int readAfterClearGuard()
{
    Optional<Guard> slot = new Guard(7);
    gCounter = 0;
    clearGuard(slot);
    return gCounter;
}

// Releasing a `Plain` runs no code of the program, so `clearPlain` has no side effect, and its
// caller returns the value that it stored before the call.
//
// IR-LABEL: nameHint("readAfterClearPlain")
// IR-NOT: load(%gCounter)
// IR: return_val(0 : Int)
[noinline]
int readAfterClearPlain()
{
    Optional<Plain> slot = new Plain(8);
    gCounter = 0;
    clearPlain(slot);
    return gCounter;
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

// The result of a call that no variable holds is a temporary. Lowering encloses the full
// expression in a temp scope and holds the result in the scope, right behind the call.
//
// LOWER-LABEL: nameHint("useTemporary")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER-NEXT: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[TEMP]])
// LOWER: call %useId(
// LOWER-NEXT: endTempScope([[SCOPE]])
//
// The object is released where the scope ends, behind the call of `useId`, although the read
// of `id` is its last use.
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

// A temporary that an operand of `?:` creates is held in the block of the operand. The scope
// ends behind the call of `useId`, in a block that cannot refer to the temporary.
//
// LOWER-LABEL: nameHint("useConditionalTemporary")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER-NEXT: ifElse(
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[TEMP]])
// LOWER: call %useId(
// LOWER-NEXT: endTempScope([[SCOPE]])
//
// `materializeTempScopes` gives the scope a variable for the reference, which is null until
// the hold stores into it, and marks the variable where the scope ends.
//
// TEMPS-LABEL: nameHint("useConditionalTemporary")
// TEMPS: [[SLOT:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// TEMPS-NEXT: store([[SLOT]], <ptr>)
// TEMPS-NEXT: ifElse(
// TEMPS: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}= call %makeGuard()
// TEMPS-NEXT: store([[SLOT]], [[TEMP]])
// TEMPS: call %useId(
// TEMPS-NEXT: [[HELD:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT]])
// TEMPS-NEXT: keepAliveUntilHere([[HELD]])
//
// The variable is a value by the time the ownership pass runs: the object on the path that
// created it, and a null reference on the other path. The pass releases it behind the call.
//
// IR-LABEL: nameHint("useConditionalTemporary")
// IR: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}= call %makeGuard()
// IR: unconditionalBranch({{.*}}, [[TEMP]])
// IR: unconditionalBranch({{.*}}, <ptr>)
// IR: param [[HELD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard)
// IR-NEXT: call %useId(
// IR-NEXT: release([[HELD]])
[noinline]
void useConditionalTemporary(bool flag)
{
    useId(flag ? makeGuard().id : 0);
}

// The object that an operand of `?:` creates is held like any other temporary, also when it is
// the value of the `?:` that the function returns. The scope ends in front of the `return`.
//
// LOWER-LABEL: nameHint("pickGuard")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[TEMP]])
// LOWER: endTempScope([[SCOPE]])
// LOWER-NEXT: return_val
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
// temporary, which is held once.
//
// LOWER-LABEL: nameHint("useElement")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER-NEXT: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[ELEMENT]])
// LOWER-NOT: holdLifetimeInTempScope
// LOWER: endTempScope([[SCOPE]])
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

// The pattern of `expand` is evaluated once for each element of the pack. A temporary of the
// pattern is held in the scope of the full expression that contains the `expand`, which ends
// behind the call that takes the elements.
//
// LOWER-LABEL: nameHint("forwardEach")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER: [[INNER:%[0-9a-zA-Z_]+]]{{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[INNER]])
// LOWER-NEXT: [[ELEMENT:%[0-9a-zA-Z_]+]]{{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[ELEMENT]])
// LOWER-NEXT: yield([[ELEMENT]])
// LOWER: call
// LOWER-NEXT: endTempScope([[SCOPE]])
//
// Specialization copies the pattern, and its holds, once for each element. For a pack of two
// guards the scope gets a variable for each of the four temporaries, and marks the variable
// of the temporary that was created last first.
//
// PACK: func %{{.*}}: Func(Void, ClassRef(%Guard), ClassRef(%Guard))
// PACK: [[SLOT1:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// PACK: [[SLOT2:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// PACK: [[SLOT3:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// PACK: [[SLOT4:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// PACK: store([[SLOT1]], {{%.*}})
// PACK: store([[SLOT2]], {{%.*}})
// PACK: store([[SLOT3]], {{%.*}})
// PACK: store([[SLOT4]], {{%.*}})
// PACK: [[HELD4:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT4]])
// PACK-NEXT: keepAliveUntilHere([[HELD4]])
// PACK-NEXT: [[HELD3:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT3]])
// PACK-NEXT: keepAliveUntilHere([[HELD3]])
// PACK-NEXT: [[HELD2:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT2]])
// PACK-NEXT: keepAliveUntilHere([[HELD2]])
// PACK-NEXT: [[HELD1:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT1]])
// PACK-NEXT: keepAliveUntilHere([[HELD1]])
// PACK-NEXT: return_val
//
// The program cannot observe the release of an `int` or a `float`, so the scope of the
// specialization for such a pack holds nothing and gets no variable.
//
// SCALARS: func %{{.*}}: Func(Void, Int, Float)
// SCALARS-NOT: var
// SCALARS-NOT: keepAliveUntilHere
// SCALARS: return_val
[noinline]
void forwardEach<each T>(expand each T values)
{
    consume(expand identity(identity(each values)));
}

// A variable, or the caller, takes over the result of a call that is its initial value, or
// the value to return, so the result is no temporary, and a scope that holds nothing is not
// kept.
//
// LOWER-LABEL: nameHint("keepGuard")
// LOWER-NOT: TempScope
// LOWER: return_val
[noinline]
Guard keepGuard()
{
    let guard = makeGuard();
    work();
    return makeGuard();
}

static bool gEnabled = true;

// The initial value of a global variable is a full expression as well, so lowering encloses
// the initializer in a temp scope, which holds the temporary that the operand of `&&` creates
// until the initial value has been computed.
//
// LOWER-LABEL: nameHint("gHasGuard")
// LOWER: [[SCOPE:%[0-9a-zA-Z_]+]]{{.*}}= beginTempScope
// LOWER: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard){{.*}}= call
// LOWER-NEXT: holdLifetimeInTempScope([[SCOPE]], [[TEMP]])
// LOWER: endTempScope([[SCOPE]])
// LOWER-NEXT: return_val
//
// `materializeTempScopes` and the ownership pass handle the initializer like the body of a
// function that returns the initial value: the scope gets a variable for the reference, and
// the object is released in front of the `return`.
//
// TEMPS-LABEL: nameHint("gHasGuard")
// TEMPS: [[SLOT:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Guard)){{.*}}= var
// TEMPS: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}= call %makeGuard()
// TEMPS-NEXT: store([[SLOT]], [[TEMP]])
// TEMPS: [[HELD:%[0-9a-zA-Z_]+]]{{.*}}= load([[SLOT]])
// TEMPS-NEXT: keepAliveUntilHere([[HELD]])
// TEMPS-NEXT: return_val
//
// IR-LABEL: nameHint("gHasGuard")
// IR: [[TEMP:%[0-9a-zA-Z_]+]]{{.*}}= call %makeGuard()
// IR: unconditionalBranch({{.*}}, [[TEMP]])
// IR: param [[HELD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Guard)
// IR-NEXT: release([[HELD]])
// IR-NEXT: return_val
static bool gHasGuard = gEnabled && makeGuard().id == 6;

// The variable takes over the result of a call that is its initial value, so the result is no
// temporary, and the scope of the initializer holds nothing and is not kept.
//
// LOWER-LABEL: nameHint("gKeptGuard")
// LOWER-NOT: TempScope
// LOWER: return_val
static Guard gKeptGuard = makeGuard();

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    holdGuard();
    holdPlain();
    holdOwner();
    assignGuard();
    readAfterAssignment(true);
    readAfterClearGuard();
    readAfterClearPlain();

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
    forwardEach(makeGuard(), makeGuard());
    let kept = keepGuard();
    if (gHasGuard)
        useId(gKeptGuard.id);
}
