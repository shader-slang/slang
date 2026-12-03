//TEST:SIMPLE_EX(filecheck=CHECK_GLSL): -lang glsl tests/glsl-intrinsic/image/iimageDimTiny.slang -stage compute -entry computeMain -target glsl
//TEST:SIMPLE_EX(filecheck=CHECK_SPV): -lang glsl tests/glsl-intrinsic/image/iimageDimTiny.slang -stage compute -entry computeMain -target spirv -emit-spirv-directly
//TEST:COMPARE_COMPUTE(targets=vk+glsl, filecheck-buffer=BUF):-entry computeMain -source-language glsl

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
buffer MyBlockName2
{
    uint data[1];
} outputBuffer;

layout(local_size_x = 1) in;

//TEST_INPUT: set image_1d = RWTexture1D(format=R32Sint, size=4, content=one, mipMaps = 1)
uniform layout(binding=0,r32i) iimage1D image_1d;

bool checkAllImageAtomicAdd()
{
    imageStore(image_1d, 0, ivec4(1));
    return true
        && imageAtomicAdd(image_1d, 0, 0) == 1
        && imageLoad(image_1d, 0).x == 1
        ;
}

// CHECK_GLSL: void main(
// CHECK_SPV: OpEntryPoint
void computeMain()
{
    outputBuffer.data[0] = uint(true
        && checkAllImageAtomicAdd()
        );
    // BUF: 1
}
