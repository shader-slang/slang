export public class Sample
{
    public float value;

    [host]
    export public __init(float v) { value = v; }
}

export public class Tag
{
    public int id;

    [host]
    export public __init(int v) { id = v; }
}

[host]
float readSample(Sample s) { return s.value; }

[host]
int readTag(Tag tag) { return tag.id; }
