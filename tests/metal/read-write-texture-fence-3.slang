// MSL orders a thread's own accesses to an `access::read_write` texture only across a `fence()`
// (MSL 4.1 section 6.13.17). Rasterizer-ordered textures are `access::read_write` too, so a write
// to one has a fence before it and after it. (shader-slang/slang#13771)

//TEST:SIMPLE(filecheck=CHECK): -target metal -entry fragMain -line-directive-mode none
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -entry fragMain

// METALLIB: define {{.*}} @fragMain

RasterizerOrderedTexture2D<float4> rov;

// CHECK: _slang_textureFence({{.*}}rov
// CHECK-NEXT: rov{{.*}}.write(
// CHECK-NEXT: _slang_textureFence({{.*}}rov
[shader("fragment")]
float4 fragMain(float4 position: SV_Position) : SV_Target
{
    uint2 p = uint2(position.xy);
    rov[p] = rov[p] + 1.0;
    return rov[p];
}
