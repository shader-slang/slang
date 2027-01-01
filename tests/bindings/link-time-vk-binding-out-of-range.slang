// Resolved binding/set values must fit uint32. Both a negative default and a
// product that wraps past INT64_MAX must be diagnosed as out of range.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv-asm -entry main -stage compute

export extern static const int NegSlot = -1;
export extern static const int64_t Big = 3037000500;

[[vk::binding(NegSlot, 1)]]
/*CHECK:
      ^^^^^^^ binding attribute resolved to an out-of-range descriptor index
      ^^^^^^^ an argument of '[[vk::binding(...)]]' or the GLSL 'binding'/'set' layout qualifier resolved to '-1', outside the valid descriptor index range [0, 4294967295]
*/
RWStructuredBuffer<uint> negResult;

[[vk::binding(Big * Big, 2)]]
/*CHECK:
      ^^^^^^^ binding attribute resolved to an out-of-range descriptor index
      ^^^^^^^ an argument of '[[vk::binding(...)]]' or the GLSL 'binding'/'set' layout qualifier resolved to '-9223372036709301616', outside the valid descriptor index range [0, 4294967295]
*/
RWStructuredBuffer<uint> wrapResult;

// Both arguments out of range: one diagnostic per attribute, reporting the binding
// argument's value.
[[vk::binding(NegSlot, NegSlot)]]
/*CHECK:
      ^^^^^^^ binding attribute resolved to an out-of-range descriptor index
      ^^^^^^^ an argument of '[[vk::binding(...)]]' or the GLSL 'binding'/'set' layout qualifier resolved to '-1', outside the valid descriptor index range [0, 4294967295]
*/
RWStructuredBuffer<uint> bothResult;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    negResult[threadID.x] = threadID.x;
    wrapResult[threadID.x] = threadID.x;
    bothResult[threadID.x] = threadID.x;
}
