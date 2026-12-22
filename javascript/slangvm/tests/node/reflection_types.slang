// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
import reflection_attributes;

export public struct Geometry
{
    public float width = 2;
}
export public class Spectrum
{
    [Frequency(0, 100, 3, "pitch")]
    [Unit("Hz")]
    public float pitch = 12.5;
    public float3 tint = float3(0.25, 0.5, 1);
    public int samples = 8;
    public bool enabled = true;
    private int seed;
    public const uint version = 1;

    [host]
    export public __init() { seed = 7; pitch = 25; }
}

export public class Detail
{
    public float weight = 2;
}

export public class Album
{
    public Spectrum band;
    public Detail detail;

    [host]
    export public __init() { band = new Spectrum(); detail = new Detail(); }
}

[host]
T helper<T>(T value) { return value; }
[host]
int identity(int x) { return x; }
