// `msad4(reference, source, accum)` returns four masked sums of absolute differences. The eight
// bytes of `source` are `source.x` followed by `source.y`, least significant byte first, and lane
// `k` of the result compares the four bytes of `reference` with source bytes `k` to `k + 3`:
//
//     result[k] = accum[k] + sum over i of (reference[i] != 0 ? abs(reference[i] - source[i + k]) : 0)
//
// The HLSL targets use the `msad4` intrinsic and every other target uses the body in the core
// module, so the same expected values pin both to this definition.

//TEST:COMPARE_COMPUTE(targets=all-metal-wgpu, filecheck-buffer=CHECK):-output-using-type

// Each case is seven values: `reference`, `source.x`, `source.y` and the four lanes of `accum`.
// The inputs come from a buffer so that no compiler folds the calls into constants.
//TEST_INPUT:ubuffer(data=[0xA100B2C3 0xD7B0C372 0x4F57C2A3 1 2 3 4  0x04030201 0 0 0 0 0 0  0 0x12345678 0x9ABCDEF0 5 6 7 8  0xFFFE8180 0x7F0001FF 0x80FF7F00 1000 2000 3000 4000  0x00000001 0x40302010 0x80706050 0 0 0 0  0x01000000 0x40302010 0x80706050 0 0 0 0], stride=4):name=inputBuffer
RWStructuredBuffer<uint> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0  0 0 0 0  0 0 0 0  0 0 0 0  0 0 0 0  0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

static const uint kCaseCount = 6;
static const uint kValuesPerCase = 7;

[numthreads(1, 1, 1)]
void computeMain()
{
    for (uint caseIndex = 0; caseIndex < kCaseCount; caseIndex++)
    {
        uint first = caseIndex * kValuesPerCase;
        uint reference = inputBuffer[first];
        uint2 source = uint2(inputBuffer[first + 1], inputBuffer[first + 2]);
        uint4 accum = uint4(
            inputBuffer[first + 3],
            inputBuffer[first + 4],
            inputBuffer[first + 5],
            inputBuffer[first + 6]);

        uint4 result = msad4(reference, source, accum);

        outputBuffer[caseIndex * 4 + 0] = result.x;
        outputBuffer[caseIndex * 4 + 1] = result.y;
        outputBuffer[caseIndex * 4 + 2] = result.z;
        outputBuffer[caseIndex * 4 + 3] = result.w;
    }
}

// The first case is the worked example in Microsoft's documentation of `msad4`. Its reference
// has one zero byte, its `accum` is non-zero, and its source bytes all differ, so every lane has
// its own value: 1 + 54 + 17 + 81, 2 + 2 + 2 + 0, 3 + 33 + 37 + 19 and 4 + 74 + 15 + 20.
// CHECK:      {{^}}153{{$}}
// CHECK-NEXT: {{^}}6{{$}}
// CHECK-NEXT: {{^}}92{{$}}
// CHECK-NEXT: {{^}}113{{$}}

// A zero source makes every difference equal to its reference byte, so each lane is the sum of
// the four reference bytes: 1 + 2 + 3 + 4.
// CHECK-NEXT: {{^}}10{{$}}
// CHECK-NEXT: {{^}}10{{$}}
// CHECK-NEXT: {{^}}10{{$}}
// CHECK-NEXT: {{^}}10{{$}}

// A zero reference masks every difference, so the result is `accum`.
// CHECK-NEXT: {{^}}5{{$}}
// CHECK-NEXT: {{^}}6{{$}}
// CHECK-NEXT: {{^}}7{{$}}
// CHECK-NEXT: {{^}}8{{$}}

// Bytes of 0x80 and above are unsigned values, and the differences have both signs:
// 1000 + 127 + 128 + 254 + 128, 2000 + 127 + 129 + 127 + 255, 3000 + 128 + 2 + 254 + 128 and
// 4000 + 1 + 129 + 127 + 0.
// CHECK-NEXT: {{^}}1637{{$}}
// CHECK-NEXT: {{^}}2638{{$}}
// CHECK-NEXT: {{^}}3512{{$}}
// CHECK-NEXT: {{^}}4257{{$}}

// A reference whose only non-zero byte is the lowest one reads source bytes 0 to 3, one per
// lane: abs(0x01 - 0x10), abs(0x01 - 0x20), abs(0x01 - 0x30) and abs(0x01 - 0x40).
// CHECK-NEXT: {{^}}15{{$}}
// CHECK-NEXT: {{^}}31{{$}}
// CHECK-NEXT: {{^}}47{{$}}
// CHECK-NEXT: {{^}}63{{$}}

// A reference whose only non-zero byte is the highest one reads source bytes 3 to 6, which cross
// from `source.x` into `source.y`: abs(0x01 - 0x40), abs(0x01 - 0x50), abs(0x01 - 0x60) and
// abs(0x01 - 0x70).
// CHECK-NEXT: {{^}}63{{$}}
// CHECK-NEXT: {{^}}79{{$}}
// CHECK-NEXT: {{^}}95{{$}}
// CHECK-NEXT: {{^}}111{{$}}
