//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk,filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=FOLD):-target spirv-asm -entry computeMain -stage compute -O0

// IR SCCP folds the arithmetic and bitwise operators on `bool` operands. The test applies each
// operator to every combination of `false` and `true`:
//
// - `&`, `|`, `^`, `~` and `!` give a `bool`. `~` on a `bool` is a logical not, because every
//   backend emits it as `!` or `OpLogicalNot`, so `~true` is `false`.
// - `+`, `-`, `*`, `<<`, `>>`, unary `-`, `/` and `%` convert the operands to `int` first, so
//   for example `true + true` is 2 and `false - true` is -1. Division and remainder use `true`
//   as the divisor; dividing by `false` is a division by zero, which
//   `tests/diagnostics/sccp-div-rem-by-zero.slang` covers.
//
// `sccp-int-compare-folding.slang` covers the comparisons of `bool` values. `&&`, `||` and `?:`
// are lowered to branches rather than to operations that SCCP folds, so they are not tested here.
//
// The operands are local variables initialized with constants, which the front end does not fold,
// so SCCP folds the operations during IR lowering. The FOLD test checks that no logical,
// arithmetic, bitwise or select instruction is left in the SPIR-V. `OpSelect` is how SPIR-V
// converts a `bool` to an `int`. The test uses `-O0` so that spirv-opt does not run and cannot
// fold the operations in place of SCCP.

//TEST_INPUT:ubuffer(data=[0], count=42, stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    bool f = false;
    bool t = true;

    // Operators with a `bool` result
    outputBuffer[0] = int(f & f);
    outputBuffer[1] = int(f & t);
    outputBuffer[2] = int(t & f);
    outputBuffer[3] = int(t & t);
    outputBuffer[4] = int(f | f);
    outputBuffer[5] = int(f | t);
    outputBuffer[6] = int(t | f);
    outputBuffer[7] = int(t | t);
    outputBuffer[8] = int(f ^ f);
    outputBuffer[9] = int(f ^ t);
    outputBuffer[10] = int(t ^ f);
    outputBuffer[11] = int(t ^ t);
    outputBuffer[12] = int(~f);
    outputBuffer[13] = int(~t);
    outputBuffer[14] = int(!f);
    outputBuffer[15] = int(!t);

    // Operators with an `int` result
    outputBuffer[16] = int(f + f);
    outputBuffer[17] = int(f + t);
    outputBuffer[18] = int(t + f);
    outputBuffer[19] = int(t + t);
    outputBuffer[20] = int(f - f);
    outputBuffer[21] = int(f - t);
    outputBuffer[22] = int(t - f);
    outputBuffer[23] = int(t - t);
    outputBuffer[24] = int(f * f);
    outputBuffer[25] = int(f * t);
    outputBuffer[26] = int(t * f);
    outputBuffer[27] = int(t * t);
    outputBuffer[28] = int(f << f);
    outputBuffer[29] = int(f << t);
    outputBuffer[30] = int(t << f);
    outputBuffer[31] = int(t << t);
    outputBuffer[32] = int(f >> f);
    outputBuffer[33] = int(f >> t);
    outputBuffer[34] = int(t >> f);
    outputBuffer[35] = int(t >> t);
    outputBuffer[36] = int(-f);
    outputBuffer[37] = int(-t);
    outputBuffer[38] = int(f / t);
    outputBuffer[39] = int(t / t);
    outputBuffer[40] = int(f % t);
    outputBuffer[41] = int(t % t);
}

// FOLD-NOT: Op{{Logical|Select|IAdd|ISub|IMul|SNegate|[SU]Div|SRem|SMod|UMod|Shift|Bitwise|Not}}

// CHECK: type: int32_t
// Operators with a `bool` result
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// Operators with an `int` result
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}2{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}-1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}1{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
