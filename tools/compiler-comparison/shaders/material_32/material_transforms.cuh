#pragma once

__device__ __forceinline__ float diffuse(float x, float y)
{
    return x * 0.91f + y * 0.07f;
}

__device__ __forceinline__ float glossy(float x, float y)
{
    return x * 0.83f + y * y * 0.13f;
}
