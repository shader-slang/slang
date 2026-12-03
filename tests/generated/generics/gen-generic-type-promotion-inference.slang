// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-generic-type-promotion-tests.py
// and regenerate by running:
//
//     python3 extras/test-generators/generate-generic-type-promotion-tests.py
//
// Generic type promotion inference: core scalar types (8-32 bit)
// Tests 30 type pair combinations.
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

//TEST:COMPARE_COMPUTE(targets=vk+glsl+cuda+cpu, filecheck-buffer=CHECK): -output-using-type -xslang -Wno-30081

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

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int idx = 0;

    // Case 0: bool + int8_t -> T = int8_t (code -1)
    {
        bool a = true;
        int8_t b = int8_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -1
    }

    // Case 1: bool + int16_t -> T = int16_t (code -2)
    {
        bool a = true;
        int16_t b = int16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -2
    }

    // Case 2: bool + int32_t -> T = int32_t (code -4)
    {
        bool a = true;
        int32_t b = 7;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 3: bool + uint8_t -> T = uint8_t (code 1)
    {
        bool a = true;
        uint8_t b = uint8_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 1
    }

    // Case 4: bool + uint16_t -> T = uint16_t (code 2)
    {
        bool a = true;
        uint16_t b = uint16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 2
    }

    // Case 5: bool + uint32_t -> T = uint32_t (code 4)
    {
        bool a = true;
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 6: bool + half -> T = half (code -2)
    {
        bool a = true;
        half b = half(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -2
    }

    // Case 7: bool + float -> T = float (code -4)
    {
        bool a = true;
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 8
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 8: int8_t + int16_t -> T = int16_t (code -2)
    {
        int8_t a = int8_t(3);
        int16_t b = int16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -2
    }

    // Case 9: int8_t + int32_t -> T = int32_t (code -4)
    {
        int8_t a = int8_t(3);
        int32_t b = 7;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 10: int8_t + uint8_t -> T = uint8_t (code 1)
    {
        int8_t a = int8_t(3);
        uint8_t b = uint8_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 1
    }

    // Case 11: int8_t + uint16_t -> T = uint16_t (code 2)
    {
        int8_t a = int8_t(3);
        uint16_t b = uint16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 2
    }

    // Case 12: int8_t + uint32_t -> T = uint32_t (code 4)
    {
        int8_t a = int8_t(3);
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 13: int8_t + float -> T = float (code -4)
    {
        int8_t a = int8_t(3);
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 14: int16_t + int32_t -> T = int32_t (code -4)
    {
        int16_t a = int16_t(3);
        int32_t b = 7;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 15: int16_t + uint8_t -> T = int16_t (code -2)
    {
        int16_t a = int16_t(3);
        uint8_t b = uint8_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -2
    }

    // Case 16: int16_t + uint16_t -> T = uint16_t (code 2)
    {
        int16_t a = int16_t(3);
        uint16_t b = uint16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 2
    }

    // Case 17: int16_t + uint32_t -> T = uint32_t (code 4)
    {
        int16_t a = int16_t(3);
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 18: int16_t + float -> T = float (code -4)
    {
        int16_t a = int16_t(3);
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 19: int32_t + uint8_t -> T = int32_t (code -4)
    {
        int32_t a = 3;
        uint8_t b = uint8_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 20: int32_t + uint16_t -> T = int32_t (code -4)
    {
        int32_t a = 3;
        uint16_t b = uint16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 21: int32_t + uint32_t -> T = uint32_t (code 4)
    {
        int32_t a = 3;
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 22: int32_t + float -> T = float (code -4)
    {
        int32_t a = 3;
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 23: uint8_t + uint16_t -> T = uint16_t (code 2)
    {
        uint8_t a = uint8_t(3);
        uint16_t b = uint16_t(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 2
    }

    // Case 24: uint8_t + uint32_t -> T = uint32_t (code 4)
    {
        uint8_t a = uint8_t(3);
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 25: uint8_t + float -> T = float (code -4)
    {
        uint8_t a = uint8_t(3);
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 26: uint16_t + uint32_t -> T = uint32_t (code 4)
    {
        uint16_t a = uint16_t(3);
        uint32_t b = 7u;
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: 4
    }

    // Case 27: uint16_t + float -> T = float (code -4)
    {
        uint16_t a = uint16_t(3);
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 28: uint32_t + float -> T = float (code -4)
    {
        uint32_t a = 3u;
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }

    // Case 29: half + float -> T = float (code -4)
    {
        half a = half(3);
        float b = float(7);
        outputBuffer[idx++] = int(add(a, b));
        // CHECK: 10
        outputBuffer[idx++] = getInferredTypeCode(a, b);
        // CHECK: -4
    }
}
