// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-generic-type-promotion-tests.py
// and regenerate by running:
//
//     python3 extras/test-generators/generate-generic-type-promotion-tests.py
//
// Generic type promotion inference: 64-bit scalar types
// Tests 46 type pair combinations.
//
// Each case validates both the arithmetic result (add) and the inferred type
// identity (getInferredTypeCode). The type code encodes sizeof(T) with sign:
//   positive = unsigned type, negative = signed or float type.
//
// Bool pairs join against integer types (the integer side is strictly
// better) and, against floating-point or pointer-sized signed types,
// through the one-off bool-loses tie-break, matching TryJoinTypes. Bool itself
// therefore never appears as an inferred type here. The bool operand's
// implicit element conversion to the joined type is intended, so the
// directives pass `-Wno-30081` to keep its E30081 warning out of the
// strict stderr check.
//
// Excluded pairs: integer+half (CPU backend cannot convert half<->int) and
// float+double (E30082 performance warning).
//
// 64-bit types (int64_t, uint64_t, double, intptr_t, uintptr_t) may
// require extensions on GPU backends, so this test runs on CPU only.

//TEST:COMPARE_COMPUTE(targets=cuda+cpu, filecheck-buffer=CHECK): -output-using-type -xslang -Wno-30081

T add<T : IArithmetic>(T a, T b)
{
    return a + b;
}

// Returns a code identifying the inferred type T:
//   sizeof(T)  for unsigned types  (T(-1) > T(0))
//  -sizeof(T)  for signed / float types
int getInferredTypeCode<T : IArithmetic>(T a, T b)
{
    if (T(-1) > T(0))
        return int(sizeof(T));
    else
        return -int(sizeof(T));
}

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int idx = 0;

    // Case 0: bool + int64_t -> T = int64_t (code -8)
    {
        bool a = true;
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 1: bool + uint64_t -> T = uint64_t (code 8)
    {
        bool a = true;
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 2: bool + intptr_t -> T = intptr_t (code -8)
    {
        bool a = true;
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 3: bool + uintptr_t -> T = uintptr_t (code 8)
    {
        bool a = true;
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 4: bool + double -> T = double (code -8)
    {
        bool a = true;
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 5: int8_t + int64_t -> T = int64_t (code -8)
    {
        int8_t a = int8_t(3);
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 6: int8_t + uint64_t -> T = uint64_t (code 8)
    {
        int8_t a = int8_t(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 7: int8_t + intptr_t -> T = intptr_t (code -8)
    {
        int8_t a = int8_t(3);
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 8: int8_t + uintptr_t -> T = uintptr_t (code 8)
    {
        int8_t a = int8_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 9: int8_t + double -> T = double (code -8)
    {
        int8_t a = int8_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 10: int16_t + int64_t -> T = int64_t (code -8)
    {
        int16_t a = int16_t(3);
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 11: int16_t + uint64_t -> T = uint64_t (code 8)
    {
        int16_t a = int16_t(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 12: int16_t + intptr_t -> T = intptr_t (code -8)
    {
        int16_t a = int16_t(3);
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 13: int16_t + uintptr_t -> T = uintptr_t (code 8)
    {
        int16_t a = int16_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 14: int16_t + double -> T = double (code -8)
    {
        int16_t a = int16_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 15: int32_t + int64_t -> T = int64_t (code -8)
    {
        int32_t a = 3;
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 16: int32_t + uint64_t -> T = uint64_t (code 8)
    {
        int32_t a = 3;
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 17: int32_t + intptr_t -> T = intptr_t (code -8)
    {
        int32_t a = 3;
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 18: int32_t + uintptr_t -> T = uintptr_t (code 8)
    {
        int32_t a = 3;
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 19: int32_t + double -> T = double (code -8)
    {
        int32_t a = 3;
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 20: uint8_t + int64_t -> T = int64_t (code -8)
    {
        uint8_t a = uint8_t(3);
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 21: uint8_t + uint64_t -> T = uint64_t (code 8)
    {
        uint8_t a = uint8_t(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 22: uint8_t + uintptr_t -> T = uintptr_t (code 8)
    {
        uint8_t a = uint8_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 23: uint8_t + double -> T = double (code -8)
    {
        uint8_t a = uint8_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 24: uint16_t + int64_t -> T = int64_t (code -8)
    {
        uint16_t a = uint16_t(3);
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 25: uint16_t + uint64_t -> T = uint64_t (code 8)
    {
        uint16_t a = uint16_t(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 26: uint16_t + uintptr_t -> T = uintptr_t (code 8)
    {
        uint16_t a = uint16_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 27: uint16_t + double -> T = double (code -8)
    {
        uint16_t a = uint16_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 28: uint32_t + int64_t -> T = int64_t (code -8)
    {
        uint32_t a = 3u;
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 29: uint32_t + uint64_t -> T = uint64_t (code 8)
    {
        uint32_t a = 3u;
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 30: uint32_t + uintptr_t -> T = uintptr_t (code 8)
    {
        uint32_t a = 3u;
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 31: uint32_t + double -> T = double (code -8)
    {
        uint32_t a = 3u;
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 32: half + double -> T = double (code -8)
    {
        half a = half(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 33: float + int64_t -> T = float (code -4)
    {
        float a = float(3);
        int64_t b = int64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 34: float + uint64_t -> T = float (code -4)
    {
        float a = float(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 35: float + intptr_t -> T = float (code -4)
    {
        float a = float(3);
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 36: float + uintptr_t -> T = float (code -4)
    {
        float a = float(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 37: int64_t + uint64_t -> T = uint64_t (code 8)
    {
        int64_t a = int64_t(3);
        uint64_t b = uint64_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 38: int64_t + intptr_t -> T = int64_t (code -8)
    {
        int64_t a = int64_t(3);
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 39: int64_t + double -> T = double (code -8)
    {
        int64_t a = int64_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 40: uint64_t + intptr_t -> T = uint64_t (code 8)
    {
        uint64_t a = uint64_t(3);
        intptr_t b = intptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 41: uint64_t + uintptr_t -> T = uint64_t (code 8)
    {
        uint64_t a = uint64_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 42: uint64_t + double -> T = double (code -8)
    {
        uint64_t a = uint64_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 43: intptr_t + uintptr_t -> T = uintptr_t (code 8)
    {
        intptr_t a = intptr_t(3);
        uintptr_t b = uintptr_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 8
    }

    // Case 44: intptr_t + double -> T = double (code -8)
    {
        intptr_t a = intptr_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }

    // Case 45: uintptr_t + double -> T = double (code -8)
    {
        uintptr_t a = uintptr_t(3);
        double b = double(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -8
    }
}
