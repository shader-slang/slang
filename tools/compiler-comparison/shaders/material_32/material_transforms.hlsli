#pragma once

float diffuse(float x, float y)
{
    return x * 0.91 + y * 0.07;
}

float glossy(float x, float y)
{
    return x * 0.83 + y * y * 0.13;
}
