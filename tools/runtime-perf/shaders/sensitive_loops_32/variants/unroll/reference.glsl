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
    uint steps = 4 + (i % 5);
    [[unroll]]
    for (uint j = 0; j < 32; ++j)
        for (uint k = 0; k < steps; ++k)
        {
            float y = inputData[(i + j * 13 + k * 7) % count];
            x = x * 0.97 + y * 0.02 + float(k) * 0.0001;
        }
    outputData[i] = x;
}
