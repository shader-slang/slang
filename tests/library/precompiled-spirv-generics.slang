// precompiled-spirv-generics.slang

// A test that uses slang-modules with embedded precompiled SPIRV and a library containing generics.
// The test compiles a library slang (export-library-generics.slang) with -embed-downstream-ir then links the
// library to entrypoint slang (this file).
// The test passes if there is no errror thrown.
// TODO: Check if final linkage used only the precompiled spirv.

//TEST:COMPILE(id=compile): tests/library/export-library-generics.slang -o tests/library/export-library-generics-spirv.slang-module -target spirv -embed-downstream-ir -profile lib_6_6 -incomplete-library
//TEST:COMPILE(wait=compile,no-downstream-validation): tests/library/precompiled-spirv-generics.slang -target spirv -stage anyhit -entry anyhit -o tests/library/linked.spirv

// The import names the module file that the first test line writes. The file has a name that
// only this test uses, because precompiled-dxil-generics.slang precompiles the same library for
// DXIL and slang-test runs the two tests at the same time. No source file has that name, so
// the import fails when the precompiled module is missing, and it cannot compile the library
// from source instead.
import "export-library-generics-spirv";

struct Payload
{
    int val;
}

struct Attributes
{
    float2 bary;
}

[shader("anyhit")]
void anyhit(inout Payload payload, Attributes attrib)
{
    payload.val = normalFunc(floor(x * y), x) + normalFuncUsesGeneric(y);
}
