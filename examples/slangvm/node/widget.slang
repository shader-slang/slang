export public class Material
{
    public float metallic;

    [host]
    export public __init(float initial)
    {
        metallic = initial;
    }
}

[host]
void fade(Material material)
{
    material.metallic *= 0.5;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void shadeKernel(RWStructuredBuffer<float> output, float metallic, float light)
{
    output[0] = metallic * light;
}

[host]
float shade(Material material, float light)
{
    let result = RWStructuredBuffer<float>::alloc(1);
    dispatch(shadeKernel, uint3(1, 1, 1))(result, material.metallic, light);
    return result.readBack(0);
}
