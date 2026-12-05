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

    float x = inputData[i];
    [[unroll]]
    for (uint j = 0; j < 32; ++j)
    {
        float y = inputData[(i + j * 17) % count];

        if (((i + j) & 3) == 0)
            x = x * 0.83 + y * y * 0.13;
        else
            x = x * 0.91 + y * 0.07;
        x = (x * 0.98 + 0.001) * 0.98 + 0.001;

    }
    outputData[i] = x;
}
