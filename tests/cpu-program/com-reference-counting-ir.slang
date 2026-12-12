//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks the reference counting that the compiler produces for references to COM interfaces:
// the ownership pass counts them with the `retain` and `release` instructions that it uses for
// class references, a reference crosses the boundary of a COM method as it is, and the
// generated C++ holds it in a pointer to the interface.
// `com-reference-counting.slang` checks that the counts balance when the code runs.

[COM("4A7D2E91-3B5C-4F08-A6D1-9E0C7B3F5A28")]
interface ICounter
{
    int getValue();
    int link(ICounter other);
}

[COM("C91E5B7A-0D34-4826-B7F3-2A6E8D1C4F95")]
interface ICounterFactory
{
    ICounter create(int value);
    void createInto(int value, out ICounter result);
}

// CPP-DAG: virtual SLANG_NO_THROW int32_t SLANG_MCALL link(ICounter_0* {{[_a-zA-Z0-9]+}}) = 0;
// CPP-DAG: virtual SLANG_NO_THROW ICounter_0* SLANG_MCALL create(int32_t {{[_a-zA-Z0-9]+}}) = 0;
// CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL createInto(int32_t {{[_a-zA-Z0-9]+}}, ICounter_0* * {{[_a-zA-Z0-9]+}}) = 0;

// The field of a class that holds a COM reference is a pointer to the interface.
//
// CPP-DAG: ICounter_0* linked_0;
class Counter : ICounter
{
    int value;
    ICounter linked;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }

    // The method borrows `other`, so the store to the field retains it, and releases the
    // reference that the field held.
    //
    // IR-LABEL: nameHint("Counter.link")
    // IR: retain([[OTHER:%[0-9a-zA-Z_]+]])
    // IR-NEXT: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= load(
    // IR-NEXT: store({{.*}}, [[OTHER]])
    // IR-NEXT: release([[OLD]])
    //
    // CPP-DAG: slang_retainComObject(other_0);
    //
    // The method that native code calls through the interface takes the reference as it is.
    //
    // CPP-DAG: virtual SLANG_NO_THROW int32_t SLANG_MCALL link(ICounter_0* {{[_a-zA-Z0-9]+}}) override;
    int link(ICounter other)
    {
        linked = other;
        return value + other.getValue();
    }
}

class CounterFactory : ICounterFactory
{
    int base;

    __init(int b)
    {
        base = b;
    }

    // The conversion to the interface takes over the reference to the new object, which the
    // caller of the method then owns.
    //
    // IR-LABEL: nameHint("CounterFactory.create")
    // IR: [[OBJECT:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Counter){{.*}}= call
    // IR-NEXT: [[COUNTER:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= makeExistential([[OBJECT]],
    // IR-NEXT: return_val([[COUNTER]])
    //
    // CPP-DAG: return static_cast<ICounter_0*>(slang_getComInterfaces(
    ICounter create(int value)
    {
        return new Counter(base + value);
    }

    // The memory of an `out` parameter has no value when the method starts, so the store of
    // the result releases nothing.
    //
    // IR-LABEL: nameHint("CounterFactory.createInto")
    // IR: [[COUNTER:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= makeExistential(
    // IR-NEXT: store({{.*}}, [[COUNTER]])
    // IR-NEXT: return_val(
    //
    // CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL createInto(int32_t {{[_a-zA-Z0-9]+}}, ICounter_0* * {{[_a-zA-Z0-9]+}}) override;
    void createInto(int value, out ICounter result)
    {
        result = new Counter(base + value);
    }
}

// The conversion of a class reference that the function only borrows retains the object.
//
// IR-LABEL: nameHint("asCounterInterface")
// IR: retain([[OBJECT:%[0-9a-zA-Z_]+]])
// IR-NEXT: [[COUNTER:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= makeExistential([[OBJECT]],
// IR-NEXT: return_val([[COUNTER]])
[noinline]
ICounter asCounterInterface(Counter counter)
{
    return counter;
}

// A `NativeRef` is the pointer of the reference, so the conversion counts nothing.
//
// IR-LABEL: nameHint("toNativeRef")
// IR-NOT: retain(
// IR: NativePtr(%ICounter){{.*}}= bitCast(
// IR-NOT: retain(
// IR: return_val(
[noinline]
NativeRef<ICounter> toNativeRef(ICounter counter)
{
    return NativeRef<ICounter>(counter);
}

// The caller owns the result of a COM method, and releases one that it does not use.
//
// IR-LABEL: nameHint("discardResult")
// IR: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= call
// IR-NEXT: release([[RESULT]])
[noinline]
void discardResult(ICounterFactory factory)
{
    factory.create(1);
}

[noinline]
int valueOf(ICounter counter)
{
    return counter.getValue();
}

// The callee of an `out` parameter does not release the reference that the argument holds, so
// the caller stores a null reference into the argument before the call, which releases it.
// The first of those stores gives the variable its first value and releases nothing.
//
// IR-LABEL: nameHint("fillTwice")
// IR: [[COUNTER:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ComPtr(%ICounter)){{.*}}= var
// IR-NEXT: store([[COUNTER]],
// IR-NEXT: call {{.*}}, [[COUNTER]])
// IR: call %valueOf(
// IR-NEXT: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%ICounter){{.*}}= load([[COUNTER]])
// IR-NEXT: store([[COUNTER]],
// IR-NEXT: release([[OLD]])
// IR-NEXT: call {{.*}}, [[COUNTER]])
//
// CPP-DAG: ICounter_0* counter_{{[0-9]+}} = nullptr;
// CPP-DAG: slang_releaseComObject(
[noinline]
int fillTwice(ICounterFactory factory)
{
    ICounter counter;
    factory.createInto(1, counter);
    int first = valueOf(counter);
    factory.createInto(2, counter);
    return first + valueOf(counter);
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    ICounterFactory factory = new CounterFactory(10);
    Counter object = new Counter(3);
    ICounter counter = asCounterInterface(object);
    Ptr<void> pointer = toNativeRef(counter);
    discardResult(factory);
    outputBuffer[0] = fillTwice(factory) + counter.link(factory.create(4)) +
                      (pointer == nullptr ? 0 : 1);
}

// The method that native code calls through the interface passes the memory of its caller on
// to `CounterFactory.createInto` without reading it, so native code can pass memory that it
// has not initialized.
//
// CPP: void CounterFactory_0::ComInterfaces::createInto(int32_t {{[_a-zA-Z0-9]+}}, ICounter_0* * [[RESULT:[_a-zA-Z0-9]+]])
// CPP-NOT: = *[[RESULT]]
// CPP: CounterFactory_createInto_0({{.*}}, [[RESULT]]);
