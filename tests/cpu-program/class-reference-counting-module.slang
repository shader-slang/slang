// A module that defines classes for `class-reference-counting-import.slang` to import.

module "class-reference-counting-module";

public class Leaf
{
    public int value;

    public __init(int v)
    {
        value = v;
    }
}

public class Branch
{
    public Leaf leaf;

    public __init(int v)
    {
        leaf = new Leaf(v);
    }
}

public Branch makeBranch(int v)
{
    return new Branch(v);
}
