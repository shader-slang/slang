//TEST:SIMPLE(filecheck=CHECK):-target host-cpp -stage compute -entry computeMain

// Checks that the compiler counts the references to COM interfaces in a module that declares no
// class, in which native code creates every object behind an interface.
// `com-reference-counting.slang` checks the counting for objects of Slang classes.

[COM("5E3A9C1D-7B24-4F60-8D1A-2C6F0E9B4A73")]
interface ICounter
{
    int getValue();
}

[DllImport("counter-library")]
ICounter createCounter(int value);

// The initializer of a global variable returns a reference that the variable owns, so the
// initializer of `gSecond` retains the reference that it reads out of `gFirst`.
//
// CHECK: ICounter_0* gSecond_0_init()
// CHECK: ICounter_0* [[FIRST:[_a-zA-Z0-9]+]] = *&gFirst_0;
// CHECK: slang_retainComObject([[FIRST]]);
static ICounter gFirst = createCounter(4);
static ICounter gSecond = gFirst;

// The function borrows `counter`, so the store retains it, and releases the reference that
// `slot` held.
//
// CHECK: static void keepCounter_0(ICounter_0* * slot_0, ICounter_0* counter_0)
// CHECK: slang_retainComObject(counter_0);
// CHECK: ICounter_0* [[OLD:[_a-zA-Z0-9]+]] = *slot_0;
// CHECK: *slot_0 = counter_0;
// CHECK: slang_releaseComObject([[OLD]]);
[noinline]
void keepCounter(inout ICounter slot, ICounter counter)
{
    slot = counter;
}

[DllImport("counter-library")]
int consumeNative(NativeRef<ICounter> native);

// The object that `createCounter` returns is a temporary, which stays alive until the full
// expression has been evaluated. The native reference that `consumeNative` receives therefore
// refers to a live object for the whole call.
//
// CHECK: int32_t consumeTemporary_0()
// CHECK: ICounter_0* [[TEMP:[_a-zA-Z0-9]+]] = createCounter_0(int(3));
// CHECK-NOT: slang_releaseComObject
// CHECK: consumeNative_0(
// CHECK: slang_releaseComObject([[TEMP]]);
[noinline]
int consumeTemporary()
{
    return consumeNative(NativeRef<ICounter>(createCounter(3)));
}

RWStructuredBuffer<int> outputBuffer;

// The caller owns the references that `createCounter` returns. `keepCounter` puts the second
// object into `slot` and releases the first. The caller releases its own reference to the
// second object after the call that borrowed it, and the reference that `slot` holds at the
// end of the scope of `slot`.
//
// CHECK: void _computeMain()
// CHECK: keepCounter_0(&slot_{{[0-9]+}}, [[SECOND:[_a-zA-Z0-9]+]]);
// CHECK: slang_releaseComObject([[SECOND]]);
// CHECK: slang_releaseComObject(slot_{{[0-9]+}});
[numthreads(1, 1, 1)]
void computeMain()
{
    ICounter slot = createCounter(1);
    keepCounter(slot, createCounter(2));
    outputBuffer[0] = slot.getValue() + consumeTemporary() + gSecond.getValue();
}
