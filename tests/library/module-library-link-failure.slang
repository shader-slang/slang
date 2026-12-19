//TEST_IGNORE_FILE:

// module-library-link-failure.slang

// A library whose SPIR-V, once precompiled with `-embed-downstream-ir`, uses the
// PhysicalStorageBuffer64 addressing model, because of the pointer parameter on `deref`.
// Linking that precompiled SPIR-V with the Logical-addressing SPIR-V of a shader that imports
// this library (see precompiled-spirv-link-failure.slang) is rejected by the SPIR-V linker.

module "module-library-link-failure";

public uint plain(uint x)
{
    return x + 2u;
}

public uint deref(uint* p)
{
    return *p;
}
