// Debug information does not decide whether a program compiles.
//
// On a target such as SPIR-V or Metal, a pointer cannot point to data that holds a resource; see
// tests/diagnostics/pointer-to-resource-in-code.slang. The functions below compile all the same,
// because no value of such a pointer type is left in their code: the compiler replaces the
// address of a resource that the code reads or writes through once by the resource itself, and
// it removes a pointer that nothing reads. With `-g2` or `-g3`, the debug variable of each local
// variable below would be the one thing left with the pointer type. The compiler drops such a
// debug variable, so the debugger does not show the variable, and the program compiles and runs
// as it does without debug information.
//
// Debug information that only names such a pointer type stays, and it is not a reason to reject
// the program either: the debug information of a function that the compiler has inlined keeps
// the type of the function, and the debug variable of a struct that no code uses keeps the struct.

//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=BUF): -output-using-type
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=BUF): -output-using-type -Xslang -g2
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=BUF): -output-using-type -Xslang -g3
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=BUF): -output-using-type -Xslang -O0 -Xslang -g2
//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute -g2 -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute -g3 -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=KEPT): -target spirv -entry computeMain -stage compute -g2
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute -g2

// `Constants` is the content of the constant buffer whose address the functions below take.
struct Constants
{
    float scale;
}

// `WithTexture` is data that holds a resource, so the compiler rejects a pointer to it that the
// code uses.
struct WithTexture
{
    Texture2D texture;
    float4 value;
}

// `Holder` has such a pointer as its field. A local variable of this type keeps its debug
// variable, where a local variable of the pointer type itself loses it.
struct Holder
{
    WithTexture* data;
}

//TEST_INPUT: cbuffer(data=[3.0 0 0 0]):name=gConstants
ConstantBuffer<Constants> gConstants;

//TEST_INPUT: Texture2D(size=4, content = one):name=inputTexture
Texture2D<float4> inputTexture;

//TEST_INPUT: ubuffer(data=[0 0 0 0], stride=8):name=gAddresses
StructuredBuffer<uint64_t> gAddresses;

//TEST_INPUT: ubuffer(data=[0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

static Texture2D<float4> cachedTexture;

// The address of a constant buffer in a local variable, which the code reads through once.
float readThroughAddress(ConstantBuffer<Constants> constants)
{
    ConstantBuffer<Constants>* constantsAddress = __getAddress(constants);
    return (*constantsAddress).scale;
}

// The address of a static texture in a local variable, which the code writes the whole texture
// through once.
[noinline]
void initializeCachedTexture()
{
    Ptr<Texture2D<float4>> cachedAddress = __getAddress(cachedTexture);
    *cachedAddress = inputTexture;
}

// A pointer, a pointer to a pointer and an array of pointers that nothing reads, next to a local
// variable of plain data, which keeps its debug variable.
float ignorePointers()
{
    WithTexture* unreadPointer = (WithTexture*)gAddresses[0];
    WithTexture** unreadPointerToPointer = (WithTexture**)gAddresses[1];
    WithTexture* unreadPointers[2] = { (WithTexture*)gAddresses[0], (WithTexture*)gAddresses[1] };
    float plainLocal = 4;
    return plainLocal;
}

// A function that is always inlined, with the address of a constant buffer as its parameter. The
// debug information of the function stays after the call is inlined.
[ForceInline]
float readScale(ConstantBuffer<Constants>* scaleAddress)
{
    return (*scaleAddress).scale;
}

float readThroughParameter(ConstantBuffer<Constants> constants)
{
    return readScale(__getAddress(constants)) * 2;
}

// Local variables of a struct with such a pointer as a field, which no code is left for. They
// keep their debug variables.
float ignoreHolders()
{
    Holder unreadHolder;
    Holder unreadCopy;
    unreadCopy = unreadHolder;
    return 5;
}

// SPIRV-NOT: %{{constantsAddress|cachedAddress|scaleAddress|unreadPointer[A-Za-z]*}} = OpExtInst
// SPIRV: %plainLocal = OpExtInst %void %{{[0-9]+}} DebugLocalVariable
// SPIRV-NOT: %{{constantsAddress|cachedAddress|scaleAddress|unreadPointer[A-Za-z]*}} = OpExtInst

// KEPT: [[READ_SCALE:%[0-9]+]] = OpString "{{readScale}}"
// KEPT-DAG: = OpExtInst %void %{{[0-9]+}} DebugFunction [[READ_SCALE]]
// KEPT-DAG: %unreadHolder = OpExtInst %void %{{[0-9]+}} DebugLocalVariable
// KEPT-DAG: %unreadCopy = OpExtInst %void %{{[0-9]+}} DebugLocalVariable

// METAL: computeMain

[numthreads(1, 1, 1)]
void computeMain()
{
    initializeCachedTexture();

    // BUF: type: float
    // BUF-NEXT: 3.0
    outputBuffer[0] = readThroughAddress(gConstants);
    // BUF-NEXT: 1.0
    outputBuffer[1] = cachedTexture.Load(int3(0, 0, 0)).x;
    // BUF-NEXT: 4.0
    outputBuffer[2] = ignorePointers();
    // BUF-NEXT: 6.0
    outputBuffer[3] = readThroughParameter(gConstants);
    // BUF-NEXT: 5.0
    outputBuffer[4] = ignoreHolders();
}
