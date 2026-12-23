//TEST_IGNORE_FILE:

// module-library-link-failure-control.slang

// The pointer-free companion of module-library-link-failure.slang: its precompiled SPIR-V uses
// the Logical addressing model, so a shader that imports it links without error
// (see precompiled-spirv-link-failure-control.slang).

module "module-library-link-failure-control";

public uint plain(uint x)
{
    return x + 2u;
}
