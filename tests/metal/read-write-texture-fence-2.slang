// MSL orders a thread's own accesses to an `access::read_write` texture only across a `fence()`
// (MSL 4.1 section 6.13.17). Every write to such a texture has a fence before it (so it cannot
// pass an earlier read) and after it (so later reads see it). (shader-slang/slang#13771)
//
// This file checks the fence for each kind of texture and each kind of write, including the
// writes that Slang creates when it lowers a partial texel store. See
// `read-write-texture-fence-1.slang` for the reason why the checks are in more than one file.

//TEST:SIMPLE(filecheck=CHECK): -target metal -entry computeMain -line-directive-mode none
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -entry computeMain

// METALLIB: define void @computeMain

RWBuffer<float> texels;
RWBuffer<uint2> pairs;
RWTexture2D<uint> counters;
RWTexture2D<float4> channels;
WTexture2D<float4> writeOnly;
Texture2D<float4> readOnly;
RWStructuredBuffer<float4> outputBuffer;

struct Targets
{
    RWTexture2D<float4> color;
    RWTexture2D<uint> counter;
}
ParameterBlock<Targets> targets;

[shader("compute")]
[numthreads(8, 8, 1)]
void computeMain(uint3 id: SV_DispatchThreadID)
{
    uint2 p = id.xy;

    // `RWBuffer` lowers to `texture_buffer<T, access::read_write>`, whose `write` takes a
    // 4-component value (MSL 4.1 section 6.13.16), so the stored value is widened.
    // CHECK-LABEL: void computeMain
    // CHECK: [[TEXEL:_S[0-9]+]] = float4(3.0f,
    // CHECK-NEXT: _slang_textureFence({{.*}}texels
    // CHECK-NEXT: texels{{.*}}.write([[TEXEL]],
    // CHECK-NEXT: _slang_textureFence({{.*}}texels
    texels[p.x] = 3.0;
    // CHECK: [[PAIR:_S[0-9]+]] = uint4(1U, 2U,
    // CHECK-NEXT: _slang_textureFence({{.*}}pairs
    // CHECK-NEXT: pairs{{.*}}.write([[PAIR]],
    // CHECK-NEXT: _slang_textureFence({{.*}}pairs
    pairs[p.x] = uint2(1, 2);

    // A later ordinary texture read must see the atomic write.
    // CHECK: _slang_textureFence({{.*}}counters
    // CHECK-NEXT: counters{{.*}}.atomic_fetch_add(
    // CHECK-NEXT: _slang_textureFence({{.*}}counters
    uint previous;
    InterlockedAdd(counters[p], 1, previous);

    // A compare-exchange is emitted as a block, and the fences surround the block.
    // CHECK: _slang_textureFence({{.*}}counters
    // CHECK: counters{{.*}}.atomic_compare_exchange_weak(
    // CHECK: }
    // CHECK-NEXT: _slang_textureFence({{.*}}counters
    InterlockedCompareExchange(counters[p], 1, 2, previous);

    // Storing one channel becomes a read, a swizzle and a write of the whole texel.
    // CHECK: channels{{.*}}.read(
    // CHECK: _slang_textureFence({{.*}}channels
    // CHECK-NEXT: channels{{.*}}.write(
    // CHECK-NEXT: _slang_textureFence({{.*}}channels
    channels[p].x = 1.0;

    // A texture in a parameter block is reached through a `constant` pointer, so the fence
    // takes the texture by value rather than calling `fence()` on the const member.
    // CHECK: [[COLOR:_S[0-9]+]] = {{.*}}->color
    // CHECK-NEXT: _slang_textureFence([[COLOR]])
    // CHECK-NEXT: [[COLOR]].write(
    // CHECK-NEXT: _slang_textureFence([[COLOR]])
    targets.color[p] = float4(4.0);

    // An atomic on a texture in a parameter block is fenced like any other texture atomic.
    // CHECK: [[COUNTER:_S[0-9]+]] = {{.*}}->counter
    // CHECK-NEXT: _slang_textureFence([[COUNTER]])
    // CHECK-NEXT: [[COUNTER]].atomic_fetch_add(
    // CHECK-NEXT: _slang_textureFence([[COUNTER]])
    InterlockedAdd(targets.counter[p], 1, previous);

    // A write-only texture has no `fence()`, and no other texture is written from here to the end
    // of the kernel, so no fence of any texture may appear between these two lines.
    // CHECK-NOT: _slang_textureFence({{.*}}writeOnly
    // CHECK: writeOnly{{.*}}.write(
    // CHECK-NOT: _slang_textureFence
    // CHECK: readOnly{{.*}}.read(
    writeOnly.Store(p, float4(5.0));

    outputBuffer[0] = float4(texels[p.x], float(counters[p]), channels[p].y, 0.0)
                      + targets.color[p] + readOnly.Load(int3(p, 0));
}
