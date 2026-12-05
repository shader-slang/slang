#version 460
#extension GL_EXT_control_flow_attributes : require
layout(local_size_x=64) in;
layout(set=0, binding=0, std430) readonly buffer Input { float inputData[]; };
layout(set=0, binding=1, std430) writeonly buffer Output { float outputData[]; };
layout(set=0, binding=2, std140) uniform Params { uint count; uint dispatchWidth; };
void main()
{
    uint i = gl_GlobalInvocationID.x + gl_GlobalInvocationID.y * dispatchWidth;
    if (i >= count) return;

    float values[16];
    [[unroll]]
    for (uint j = 0; j < 16; ++j)
        values[j] = inputData[(i + j * 17) % count] + float(j) * 0.001;
    float x = 0.0;
    [[unroll]]
    for (uint k = 0; k < 32; ++k)
    {
        uint a = (i + k * 7) % 16;
        uint b = (a + 3) % 16;
        values[a] = values[a] * 0.91 + values[b] * 0.07;
        x += values[a];
    }
    outputData[i] = x / float(32);
}
