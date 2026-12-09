// MSL orders a thread's own accesses to an `access::read_write` texture only across a `fence()`
// (MSL 4.1 section 6.13.17). Every write to such a texture has a fence before it (so it cannot
// pass an earlier read) and after it (so later reads see it). (shader-slang/slang#13771)
//
// This file checks where the fence goes around a write in a callee, in a loop and on an element
// of a texture array. `read-write-texture-fence-2.slang` checks the kinds of texture and the
// kinds of write, and `read-write-texture-fence-3.slang` checks rasterizer-ordered textures.
// Apple's compiler accepts at most 8 `access::read_write` textures in one kernel, so these
// checks are in more than one file.

//TEST:SIMPLE(filecheck=CHECK): -target metal -entry computeMain -line-directive-mode none
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -entry computeMain

// METALLIB: define void @computeMain

RWTexture2D<float4> img;
RWTexture2DArray<float> layers;
RWTexture2D<float4> tiles[2];
RWTexture2D<uint> flags;
RWStructuredBuffer<float4> outputBuffer;

// The checks follow the order in which the functions are emitted. That is the order of
// their first calls in `computeMain`, so the definitions below have the same order.

// Each iteration reads the texel the previous iteration wrote, so the fence stays in the loop
// body around the write rather than moving before the loop or after it.
// CHECK-LABEL: void accumulate
// CHECK: for
// CHECK: img{{.*}}.read(
// CHECK: _slang_textureFence({{.*}}img
// CHECK-NEXT: img{{.*}}.write(
// CHECK-NEXT: _slang_textureFence({{.*}}img
// CHECK-NEXT: i_{{[0-9]+}} = i_{{[0-9]+}} + 1U;
// CHECK-NEXT: }
[noinline]
void accumulate(uint2 p, uint count)
{
    for (uint i = 0; i < count; i++)
        img[p] = img[p] + float(i);
}

// The fence on an element of a texture array names the same element as the write, so the array
// of handles stays in the kernel context instead of being copied into a local.
// CHECK-LABEL: void writeTile
// CHECK-NOT: array<texture2d
// CHECK: _slang_textureFence({{.*}}->tiles_{{[0-9]+}}[i_{{[0-9]+}}])
// CHECK-NEXT: ->tiles_{{[0-9]+}}[i_{{[0-9]+}}].write(
// CHECK-NEXT: _slang_textureFence({{.*}}->tiles_{{[0-9]+}}[i_{{[0-9]+}}])
[noinline]
void writeTile(uint i, uint2 p)
{
    tiles[i][p] = float4(6.0);
}

// Write-after-read on one texel: without a fence between them, Metal may move the write ahead of
// the read, and `seen` could then come back as 42. Dawn hit this on Apple M1 (crbug.com/417296309).
// CHECK-LABEL: uint markSeen
// CHECK: flags{{.*}}.read(
// CHECK: _slang_textureFence({{.*}}flags
// CHECK-NEXT: flags{{.*}}.write(
// CHECK-NEXT: _slang_textureFence({{.*}}flags
[noinline]
uint markSeen(uint2 p)
{
    uint seen = flags[p];
    flags[p] = 42;
    return seen;
}

// A write in a callee is fenced in the callee, so a read in the caller sees it.
// CHECK-LABEL: void writeLayer
// CHECK: _slang_textureFence({{.*}}layers
// CHECK-NEXT: layers{{.*}}.write(
// CHECK-NEXT: _slang_textureFence({{.*}}layers
[noinline]
void writeLayer(uint2 p)
{
    layers[uint3(p, 1)] = 2.0;
}

[shader("compute")]
[numthreads(8, 8, 1)]
void computeMain(uint3 id: SV_DispatchThreadID)
{
    uint2 p = id.xy;

    accumulate(p, id.z);
    writeTile(id.z & 1, p);
    uint seen = markSeen(p);

    // The read-modify-write from the issue: the second read must see the write.
    // CHECK-LABEL: void computeMain
    // CHECK: img{{.*}}.read(
    // CHECK: _slang_textureFence({{.*}}img
    // CHECK-NEXT: img{{.*}}.write(
    // CHECK-NEXT: _slang_textureFence({{.*}}img
    img[p] = img[p] * 0.5 + 1.0;
    outputBuffer[p.y * 64 + p.x] = img[p];

    writeLayer(p);
    outputBuffer[0] = float4(layers[uint3(p, 1)]) + float(seen);
}
