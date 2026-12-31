// The core-module values built on WorkgroupSize() follow it: WaveGetNumWaves() and the GLSL
// gl_WorkGroupSize property read the dispatched size on Metal and CUDA, and keep the
// [numthreads] constant on targets whose pipeline fixes the workgroup size.

//TEST:SIMPLE(filecheck=METALWAVES): -target metal -stage compute -entry wavesOnly
//TEST:SIMPLE(filecheck=CUDAWAVES): -target cuda -stage compute -entry wavesOnly
//TEST:SIMPLE(filecheck=HLSLWAVES): -target hlsl -stage compute -entry wavesOnly
//TEST:SIMPLE(filecheck=METALGLSL): -target metal -stage compute -entry glslSize
//TEST:SIMPLE(filecheck=CUDAGLSL): -target cuda -stage compute -entry glslSize
//TEST:SIMPLE(filecheck=HLSLGLSL): -target hlsl -stage compute -entry glslSize

// METALWAVES: {{\[\[}}kernel{{\]\]}} void wavesOnly({{.*}}uint3 [[WSIZE:[A-Za-z0-9_]+]] {{\[\[}}dispatch_threads_per_threadgroup{{\]\]}}
// METALWAVES: [[WSIZE]]

// CUDAWAVES: WaveGetNumWaves
// CUDAWAVES: blockDim
// CUDAWAVES: void wavesOnly(

// The [numthreads] size folds into the wave count: 64 threads.
// HLSLWAVES: WaveGetNumWaves
// HLSLWAVES: {{\(64U? \+}}
// HLSLWAVES: void wavesOnly(

// METALGLSL: {{\[\[}}kernel{{\]\]}} void glslSize({{.*}}uint3 [[GSIZE:[A-Za-z0-9_]+]] {{\[\[}}dispatch_threads_per_threadgroup{{\]\]}}
// METALGLSL: [[GSIZE]]
// METALGLSL-NOT: {{= 421U?;}}

// CUDAGLSL: void glslSize(
// CUDAGLSL-NOT: {{= 421U?;}}
// CUDAGLSL: blockDim
// CUDAGLSL-NOT: {{= 421U?;}}

// HLSLGLSL: void glslSize(
// HLSLGLSL: {{= 421U?;}}

// gl_WorkGroupSize comes from the glsl module.
import glsl;

RWStructuredBuffer<uint> outputBuffer;

// Derives the wave count from the workgroup size.
[numthreads(64, 1, 1)]
void wavesOnly(uint3 gtid: SV_GroupThreadID)
{
    outputBuffer[gtid.x] = WaveGetNumWaves();
}

[numthreads(4, 2, 1)]
void glslSize(uint3 gtid: SV_GroupThreadID)
{
    uint3 size = gl_WorkGroupSize;
    outputBuffer[gtid.y * 4 + gtid.x] = size.x * 100 + size.y * 10 + size.z;
}
