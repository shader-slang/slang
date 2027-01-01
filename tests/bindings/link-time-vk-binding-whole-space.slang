// A ParameterBlock occupies whole descriptor sets and requires binding 0.
// The default succeeds; linking SpaceSlot = 3 must fail. Non-exhaustive checking
// allows duplicate and overlap diagnostics from linking.

//TEST:COMPILE: tests/bindings/link-time-vk-binding-whole-space.slang -o tests/bindings/link-time-vk-binding-whole-space.slang-module
//TEST:COMPILE: tests/bindings/link-time-vk-binding-whole-space-lib.slang -o tests/bindings/link-time-vk-binding-whole-space-lib.slang-module
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK, non-exhaustive): -r tests/bindings/link-time-vk-binding-whole-space.slang-module -r tests/bindings/link-time-vk-binding-whole-space-lib.slang-module -target spirv-asm -stage compute -entry main

export extern static const int SpaceSlot = 0;

struct Params
{
    RWStructuredBuffer<uint> data;
};

[[vk::binding(SpaceSlot, 2)]]
/*CHECK:
      ^^^^^^^ whole descriptor set requires binding 0
      ^^^^^^^ shader parameter 'params' consumes whole descriptor sets, so the binding must be in the form '[[vk::binding(0, ...)]]'; the non-zero binding '3' is not allowed
*/
ParameterBlock<Params> params;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    params.data[threadID.x] = threadID.x;
}
