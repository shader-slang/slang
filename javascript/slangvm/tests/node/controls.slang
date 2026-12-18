// A library can export overloaded constructors without any free functions.
export public class Controls
{
    public bool enabled;
    public int offset;
    public uint samples;
    public double scale;
    public half opacity;
    public const uint reserved = 0;
    private int seed;
    internal int revision;

    [host]
    export public int shifted(int amount) { return offset + amount; }

    [host]
    export public static int twice(int value) { return value * 2; }

    [host]
    export public __init(int initial)
    {
        seed = initial;
        revision = 0;
        enabled = true;
        offset = seed + 1;
        samples = 4;
        scale = 1.0;
    }

    [host]
    export public __init(int initial, bool active)
    {
        seed = initial;
        revision = 0;
        enabled = active;
        offset = seed + 2;
        samples = 8;
        scale = 1.0;
    }
}

export public class Panel
{
    public Controls controls;

    [host]
    export public __init(int initial)
    {
        controls = new Controls(initial);
    }

    [host]
    export public __init(Controls initial)
    {
        controls = initial;
    }
}
