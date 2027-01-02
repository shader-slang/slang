#version 450
// We spell CUDA surface accesses only for 1D, 2D and 3D textures and 1D and 2D array textures,
// so a write through the subscript of a cube image is rejected on CUDA (shader-slang/slang#12627).
// The CUDA header target runs the same lowering, so it reports the same errors.

//TEST:SIMPLE(diag=CHECK, non-exhaustive): -lang glsl -target cuda -entry main -stage compute
//TEST:SIMPLE(diag=CHECK, non-exhaustive): -lang glsl -target cuh -entry main -stage compute

layout(local_size_x = 1) in;
layout(r32f) uniform imageCube gImage;

void main()
{
    gImage[ivec3(0)].x = 1.0f;
//CHECK:               ^ error E56118
//CHECK:               ^ this write to a texel is lowered to CUDA surface calls, which Slang spells only for 1D, 2D and 3D textures and 1D and 2D array textures.
}
