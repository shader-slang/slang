#include "material_transforms.slangh"

public struct Layer<T : Transform> : Transform
{
    public T inner;
    public float apply(float x, float y) { return inner.apply(x, y) * 0.98 + 0.001; }
}

public float evaluate<T : Transform>(T t, float x, float y)
{
    return t.apply(x, y);
}
