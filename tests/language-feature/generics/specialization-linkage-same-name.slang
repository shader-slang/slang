// Specializations of one generic get different linkage names when their arguments are built from
// structs that have the same name in two modules.
//
// This file and `specialization-linkage-same-name-lib.slang` each declare a `struct S`, and each
// specializes the generic conformance `Wrapper<T> : IValue` from the library with `S[4]` and with
// `Optional<S>`. The linkage name of a specialization is the name of the generic followed by a
// digest of the arguments. An array or an optional has no mangled name, and its display name
// `array<S,4>` does not say which module `S` is from. A digest of the display names is therefore
// the same for the specializations of the two modules. Their witness tables then share one
// sequential ID, and the compiler reports "duplicate type conformance sequential ID" for the
// `createDynamicObject` call.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

import "specialization-linkage-same-name-lib";

// The library declares a `struct S` as well, with one field.
struct S
{
    int x;
    int y;
}

IValue makeLocalValue(int kind)
{
    if (kind == 0)
    {
        Wrapper<S[4]> array = {};
        return array;
    }
    Wrapper<Optional<S>> optional = {};
    return optional;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 16
    outputBuffer[0] = makeLibValue(0).get();
    // CHECK-NEXT: 8
    outputBuffer[1] = makeLibValue(1).get();
    // CHECK-NEXT: 32
    outputBuffer[2] = makeLocalValue(0).get();
    // CHECK-NEXT: 12
    outputBuffer[3] = makeLocalValue(1).get();

    // The compiler chooses the ID of each conformance, so we collect one bit for the size that
    // each of the four IDs gives. The four bits are all set only when each ID selects a different
    // conformance.
    int sizes = 0;
    for (int id = 0; id < 4; id++)
    {
        IValue value = createDynamicObject<IValue, int>(id, 0);
        sizes |= 1 << (value.get() / 4);
    }
    // CHECK-NEXT: 284
    outputBuffer[4] = sizes;
}
