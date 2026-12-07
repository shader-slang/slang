#pragma once
#include "material_transforms.hlsli"

float evaluateMaterial(float x, float y, bool useGlossy)
{
    x = useGlossy ? glossy(x, y) : diffuse(x, y);
    return (x * 0.98 + 0.001) * 0.98 + 0.001;
}
