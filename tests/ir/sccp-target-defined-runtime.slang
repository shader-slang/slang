//TEST:COMPARE_COMPUTE(targets=all-wgpu-dx11-dx12, filecheck-buffer=CHECK):-output-using-type -xslang -Wno-30005

// Signed `MIN / -1`, signed `MIN % -1`, and shifts whose count is negative or at least the width
// of the shifted type have a target-defined value, so IR SCCP reports them and leaves them
// unfolded. This test runs such operations on the targets that accept them, to check that each
// target compiles and runs them. The values are not checked, because they depend on the target;
// the last value is well defined and confirms that the shader ran. WGSL and D3D reject these
// operations with E56116, so the test does not run on WebGPU, D3D11 or D3D12;
// `tests/diagnostics/target-defined-value-not-supported-on-target.slang` covers the error.
//
// The operands are local variables initialized with constants, which the front end does not fold,
// so the operations reach SCCP with constant operands. The test disables the target-defined value
// warning (E30005), because a warning on standard error fails a `COMPARE_COMPUTE` test;
// `sccp-div-rem-target-defined.slang` and `tests/bugs/sccp-signed-rsh-overflow.slang` cover the IR
// and the diagnostics.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int intMin = int(0x80000000U);
    int minusOne = -1;
    int one = 1;
    uint uOne = 1;
    int width = 32;

    outputBuffer[0] = intMin / minusOne;
    outputBuffer[1] = intMin % minusOne;
    outputBuffer[2] = one << width;
    outputBuffer[3] = one << minusOne;
    outputBuffer[4] = minusOne >> width;
    outputBuffer[5] = one >> minusOne;
    outputBuffer[6] = int(uOne << width);
    outputBuffer[7] = int(uOne << minusOne);
    outputBuffer[8] = int(uOne >> width);
    outputBuffer[9] = int(uOne >> minusOne);

    // Well defined: -4 >> 1 == -2.
    int minusFour = -4;
    outputBuffer[10] = minusFour >> one;
}

// CHECK: int32_t
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^-?[0-9]+$}}
// CHECK-NEXT: {{^}}-2{{$}}
