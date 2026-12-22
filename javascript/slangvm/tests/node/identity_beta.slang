export public class Sample
{
    public float value;
    public float weight;

    [host]
    export public __init(float v, float w)
    {
        value = v;
        weight = w;
    }
}

export public class Tag
{
    public int id;

    [host]
    export public __init(int v) { id = v; }
}

[host]
float readSample(Sample s) { return s.value * s.weight; }

[host]
int readTag(Tag tag) { return tag.id; }
