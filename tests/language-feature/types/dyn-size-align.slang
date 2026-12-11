// Box size includes storage for the payload and its runtime metadata.
// We query the type and a value in each language mode, using the implicit spelling
// before Slang 202c and the explicit spelling in Slang 2025 and Slang 202c.
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-xslang -std -xslang legacy -xslang -DIMPLICIT_BOX -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-xslang -std -xslang 2025 -xslang -DIMPLICIT_BOX -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-xslang -std -xslang 2025 -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-xslang -std -xslang 2026 -xslang -DIMPLICIT_BOX -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-xslang -std -xslang 202c -output-using-type

// The size attribute makes the payload storage larger than the runtime metadata.
[anyValueSize(32)]
interface IValue {}

// The empty conforming value fits in the box without affecting its footprint.
struct Value : IValue {}

#ifdef IMPLICIT_BOX
typealias Box = IValue;
#else
typealias Box = dyn IValue;
#endif

//TEST_INPUT:ubuffer(count=4, stride=4):out
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Box value = Value();
    outputBuffer[0] = sizeof(value);
    outputBuffer[1] = alignof(value);
    outputBuffer[2] = sizeof(Box);
    outputBuffer[3] = alignof(Box);
}

// The 32-byte payload storage and 16-byte runtime metadata give a 48-byte box.
// CHECK: type: int32_t
// CHECK-NEXT: {{^48$}}
// CHECK-NEXT: {{^4$}}
// CHECK-NEXT: {{^48$}}
// CHECK-NEXT: {{^4$}}
