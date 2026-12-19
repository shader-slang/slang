// precompiled-spirv-link-failure-control.slang

// The control case for precompiled-spirv-link-failure.slang: the imported library has no
// pointer-taking function, so both SPIR-V modules use the Logical addressing model and the link
// step succeeds. The compile must keep exiting 0 and linking; `runCompile` only checks the exit
// code, so the linked output itself is pinned at unit level, where the accepted-link tests verify
// the artifact's blob contents. `-O0` keeps the SPIR-V optimizer out of the run, so the downstream
// step under test is exactly the link. The second command skips downstream validation because validation
// examines the shader's own pre-link module, whose import of the library emits `OpCapability
// Linkage`, which SPIR-V validation rejects -- the linked module itself has the Linkage
// capability removed by SPIRV-Tools and is never validated here.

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
