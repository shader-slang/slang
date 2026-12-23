// precompiled-spirv-link-failure.slang

// A shader that imports a precompiled library whose SPIR-V (PhysicalStorageBuffer64, because of
// `deref(uint*)`) conflicts with this shader's own Logical addressing model, even though `deref`
// is never called: the SPIR-V link step merges the whole precompiled module. The linker rejects
// the pair, and the failure used to be completely silent -- slangc exited 0, wrote no output, and
// the SPIRV-Tools message was printf'd straight to stdout instead of reported as a diagnostic.
// The link failure must now be an error diagnostic that carries the linker message, and the
// compile must exit non-zero. `-O0` keeps the SPIR-V optimizer out of the run, so the downstream
// step under test is exactly the link.

//TEST:COMPILE(id=lib): tests/library/module-library-link-failure.slang -o tests/library/module-library-link-failure.slang-module -target spirv -embed-downstream-ir -incomplete-library
//TEST:SIMPLE(wait=lib, exit-code=2, filecheck=CHECK): -r tests/library/module-library-link-failure.slang-module -target spirv -entry main -stage compute -O0

import "module-library-link-failure";

[[vk::binding(0, 0)]] RWStructuredBuffer<uint> data;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    data[id.x] = plain(id.x);
}

//CHECK: error[E00118]
//CHECK: failed to link the SPIR-V modules of this compile:{{.*}}Conflicting addressing models
