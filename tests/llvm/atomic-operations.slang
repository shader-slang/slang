//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=IR): -target llvm-shader-ir -entry computeMain -stage compute -O0 -DCHECK_INSTRUCTIONS

// Checks the atomic operations that the LLVM back end emits. Each operation works on an element
// of a buffer and gives the value from before the operation, and the test records that value
// together with the value that the operation left. The last operation works on a `groupshared`
// variable, the other kind of memory that an atomic operation accepts.
//
// The second test line checks the instruction that the back end selects for each operation:
// the type of the value decides between the integer and the floating-point form, and between
// the signed and the unsigned comparison. It also compiles the minimum and the maximum of a
// floating-point value, which the first line leaves out because their code can call the C
// math library.

//TEST_INPUT:set signedValues = ubuffer(data=[10], stride=4)
RWStructuredBuffer<int> signedValues;

//TEST_INPUT:set unsignedValues = ubuffer(data=[10], stride=4)
RWStructuredBuffer<uint> unsignedValues;

//TEST_INPUT:set wideValues = ubuffer(data=[10 0], stride=8)
RWStructuredBuffer<int64_t> wideValues;

//TEST_INPUT:set floatValues = ubuffer(data=[1.5], stride=4)
RWStructuredBuffer<float> floatValues;

groupshared int gShared;

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// `record` appends the value that an operation gave and the value that it left to the output.
void record(inout int count, int previous, int current)
{
    outputBuffer[count++] = previous;
    outputBuffer[count++] = current;
}

// `quarters` returns `value` in quarters, which is a whole number for the values of the test.
int quarters(float value)
{
    return int(value * 4.0f);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int count = 0;

    // CHECK: 10
    // CHECK-NEXT: 3
    // IR: atomicrmw xchg ptr {{.*}}, i32 3 monotonic
    int previous = __atomic_exchange(signedValues[0], 3);
    record(count, previous, signedValues[0]);

    // The value is the expected one, so the operation stores the new value.
    // CHECK-NEXT: 3
    // CHECK-NEXT: 7
    // IR: cmpxchg ptr {{.*}}, i32 3, i32 7 monotonic monotonic
    previous = __atomic_compare_exchange(signedValues[0], 3, 7);
    record(count, previous, signedValues[0]);

    // The value is not the expected one, so the operation leaves it.
    // CHECK-NEXT: 7
    // CHECK-NEXT: 7
    // IR: cmpxchg ptr {{.*}}, i32 3, i32 9 seq_cst acquire
    previous = __atomic_compare_exchange(
        signedValues[0],
        3,
        9,
        MemoryOrder.SeqCst,
        MemoryOrder.Acquire);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 7
    // CHECK-NEXT: 12
    // IR: atomicrmw add ptr {{.*}}, i32 5 monotonic
    previous = __atomic_add(signedValues[0], 5);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 12
    // CHECK-NEXT: 10
    // IR: atomicrmw sub ptr {{.*}}, i32 2 acq_rel
    previous = __atomic_sub(signedValues[0], 2, MemoryOrder.AcquireRelease);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 10
    // CHECK-NEXT: 2
    // IR: atomicrmw and ptr {{.*}}, i32 6 monotonic
    previous = __atomic_and(signedValues[0], 6);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 2
    // CHECK-NEXT: 14
    // IR: atomicrmw or ptr {{.*}}, i32 12 monotonic
    previous = __atomic_or(signedValues[0], 12);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 14
    // CHECK-NEXT: 11
    // IR: atomicrmw xor ptr {{.*}}, i32 5 monotonic
    previous = __atomic_xor(signedValues[0], 5);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 11
    // CHECK-NEXT: 12
    // IR: atomicrmw add ptr {{.*}}, i32 1 monotonic
    previous = __atomic_increment(signedValues[0]);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: 12
    // CHECK-NEXT: 11
    // IR: atomicrmw sub ptr {{.*}}, i32 1 release
    previous = __atomic_decrement(signedValues[0], MemoryOrder.Release);
    record(count, previous, signedValues[0]);

    // A signed value compares as a signed number.
    // CHECK-NEXT: 11
    // CHECK-NEXT: -4
    // IR: atomicrmw min ptr {{.*}}, i32 -4 monotonic
    previous = __atomic_min(signedValues[0], -4);
    record(count, previous, signedValues[0]);

    // CHECK-NEXT: -4
    // CHECK-NEXT: -2
    // IR: atomicrmw max ptr {{.*}}, i32 -2 monotonic
    previous = __atomic_max(signedValues[0], -2);
    record(count, previous, signedValues[0]);

    // An unsigned value compares as an unsigned number: 4000000000 has the bits of a negative
    // `int`, and it is the larger of the two values.
    // CHECK-NEXT: 10
    // CHECK-NEXT: 10
    // IR: atomicrmw umin ptr {{.*}}, i32 -294967296 monotonic
    uint previousUnsigned = __atomic_min(unsignedValues[0], 4000000000u);
    record(count, int(previousUnsigned), int(unsignedValues[0]));

    // CHECK-NEXT: 10
    // CHECK-NEXT: 4000
    // IR: atomicrmw umax ptr {{.*}}, i32 -294967296 monotonic
    previousUnsigned = __atomic_max(unsignedValues[0], 4000000000u);
    record(count, int(previousUnsigned), int(unsignedValues[0] / 1000000u));

    // CHECK-NEXT: 10
    // CHECK-NEXT: 5000
    // IR: atomicrmw add ptr {{.*}}, i64 4999999990 seq_cst
    int64_t previousWide = __atomic_add(wideValues[0], 4999999990LL, MemoryOrder.SeqCst);
    record(count, int(previousWide), int(wideValues[0] / 1000000));

    // A floating-point value takes the floating-point form of an operation.
    // CHECK-NEXT: 6
    // CHECK-NEXT: 14
    // IR: atomicrmw fadd ptr {{.*}}, float 2.000000e+00 monotonic
    float previousFloat = __atomic_add(floatValues[0], 2.0f);
    record(count, quarters(previousFloat), quarters(floatValues[0]));

    // CHECK-NEXT: 14
    // CHECK-NEXT: 12
    // IR: atomicrmw fsub ptr {{.*}}, float 5.000000e-01 monotonic
    previousFloat = __atomic_sub(floatValues[0], 0.5f);
    record(count, quarters(previousFloat), quarters(floatValues[0]));

    // CHECK-NEXT: 12
    // CHECK-NEXT: 10
    // IR: atomicrmw xchg ptr {{.*}}, float 2.500000e+00 monotonic
    previousFloat = __atomic_exchange(floatValues[0], 2.5f);
    record(count, quarters(previousFloat), quarters(floatValues[0]));

    // The operation compares the bits of the two values.
    // CHECK-NEXT: 10
    // CHECK-NEXT: 18
    // IR: cmpxchg ptr {{.*}}, i32 {{.*}}, i32 {{.*}} monotonic monotonic
    previousFloat = __atomic_compare_exchange(floatValues[0], 2.5f, 4.5f);
    record(count, quarters(previousFloat), quarters(floatValues[0]));

    // CHECK-NEXT: 20
    // CHECK-NEXT: 23
    // IR: atomicrmw add ptr {{.*}}, i32 3 monotonic
    gShared = 20;
    previous = __atomic_add(gShared, 3);
    record(count, previous, gShared);

#if defined(CHECK_INSTRUCTIONS)
    // IR: atomicrmw fmin ptr {{.*}}, float 1.250000e+00 monotonic
    previousFloat = __atomic_min(floatValues[0], 1.25f);
    // IR: atomicrmw fmax ptr {{.*}}, float 8.000000e+00 monotonic
    previousFloat = __atomic_max(floatValues[0], 8.0f);
#endif
}
