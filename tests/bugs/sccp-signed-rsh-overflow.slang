//TEST:COMPARE_COMPUTE(targets=all-wgpu, filecheck-buffer=CHECK):-output-using-type
//DIAGNOSTIC_TEST:SIMPLE(diag=DIAG,exit-code=0): -target hlsl

// Test SCCP constant folding of signed right shift when shift count >= bit width.
// Negative or oversized shift triggers a warning about target-defined value.
// Regular right shifts extend the sign bit.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

struct RshTest0<let V : int, let S : int>
{
    static int compute() { return V >> S; }
//DIAG:                             ^^ target-defined value
//DIAG:                             ^^ the value of expression -1 >> 32 is target-defined.
};

struct RshTest1<let V : int, let S : int>
{
    static int compute() { return V >> S; }
//DIAG:                             ^^ target-defined value
//DIAG:                             ^^ the value of expression -1 >> 33 is target-defined.
};

struct RshTest2<let V : int, let S : int>
{
    static int compute() { return V >> S; }
//DIAG:                             ^^ target-defined value
//DIAG:                             ^^ the value of expression 1 >> -1 is target-defined.
};

struct RshTest3<let V : int, let S : int>
{
    static int compute() { return V >> S; }
//DIAG:                             ^^ target-defined value
//DIAG:                             ^^ the value of expression 1 >> 2147483647 is target-defined.
};

struct RshTest4<let V : int, let S : int>
{
    static int compute() { return V >> S; }
//DIAG:                             ^^ target-defined value
//DIAG:                             ^^ the value of expression 1 >> -2147483648 is target-defined.
};

[numthreads(1, 1, 1)]
void computeMain()
{
    // target-defined
    outputBuffer[0] = RshTest0<-1, 32>.compute();

    // target-defined
    outputBuffer[1] = RshTest1<-1, 33>.compute();

    // target-defined
    outputBuffer[2] = RshTest2<1, -1>.compute();

    // target-defined
    outputBuffer[3] = RshTest3<1, 2147483647>.compute();

    // target-defined
    outputBuffer[4] = RshTest4<1, -2147483648>.compute();

    // Normal case (shift < bitWidth): -4 >> 1 => -2
    outputBuffer[5] = RshTest0<-4, 1>.compute();

    // Normal case (shift < bitWidth): 16 >> 2 => 4
    outputBuffer[6] = RshTest0<16, 2>.compute();
}

// CHECK: int32_t

// Just check that the first 5 output values are numbers
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}

// Final output value is well-defined
// CHECK-NEXT: {{^-2$}}
// CHECK-NEXT: {{^4$}}
