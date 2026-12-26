//TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute
//TEST:SIMPLE(diag=DXIL):-target dxil -profile cs_6_0 -entry computeMain

// Diagnose the uninitialized read at the use and the unsupported local storage at the declaration.

Texture2D<float4> texA;
Texture2D<float4> texB;
RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Texture2D<float4> t[2];
//CHECK:              ^ opaque type in local variable is not supported for Khronos targets
//CHECK:              ^ cannot be placed in a function-local variable
//DXIL:               ^ target cannot represent an opaque value in mutable local storage
//DXIL:               ^ mutable local storage contains an opaque value of type 'Texture2D'
    uint w0, w1, h;
    t[0].GetDimensions(w0, h);
//CHECK:              ^ use of uninitialized variable
//CHECK:              ^ use of uninitialized variable 't'
//DXIL:               ^ use of uninitialized variable
//DXIL:               ^ use of uninitialized variable 't'
    t[0] = texA;
    t[1] = texB;
    t[1].GetDimensions(w1, h);
    outputBuffer[0] = w0 + w1;
}
