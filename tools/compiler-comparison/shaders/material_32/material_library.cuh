#pragma once
#include "material_transforms.cuh"

__device__ __forceinline__ float evaluateMaterial(float x, float y, bool useGlossy)
{
    x = useGlossy ? glossy(x, y) : diffuse(x, y);
    return (x * 0.98f + 0.001f) * 0.98f + 0.001f;
}
