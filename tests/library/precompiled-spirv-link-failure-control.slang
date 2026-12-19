// precompiled-spirv-link-failure-control.slang

// The control case for precompiled-spirv-link-failure.slang: the imported library has no
// pointer-taking function, so both SPIR-V modules use the Logical addressing model and the link
// step succeeds. The compile must keep exiting 0 and produce SPIR-V output. The linked module
// retains the Linkage capability from the `-incomplete-library` precompilation, which SPIR-V
// validation rejects, so the second command skips downstream validation like
// precompiled-spirv-pointer-param.slang does.

//TEST:COMPILE(id=libc): tests/library/module-library-link-failure-control.slang -o tests/library/module-library-link-failure-control.slang-module -target spirv -embed-downstream-ir -incomplete-library
//TEST:COMPILE(wait=libc,no-downstream-validation): tests/library/precompiled-spirv-link-failure-control.slang -target spirv -entry main -stage compute -O0 -o tests/library/linked.spirv

import "module-library-link-failure-control";

[[vk::binding(0, 0)]] RWStructuredBuffer<uint> data;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    data[id.x] = plain(id.x);
}
