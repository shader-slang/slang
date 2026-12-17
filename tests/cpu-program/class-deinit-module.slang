// A module that defines classes with deinitializers for `class-deinit-import.slang` to import.

module "class-deinit-module";

public class Resource
{
    public int id;

    public __init(int i)
    {
        id = i;
        printf("  open %d\n", id);
    }

    __deinit
    {
        printf("  close %d\n", id);
    }
}

public class ResourcePair
{
    public Resource first;
    public Resource second;

    public __init(int base)
    {
        first = new Resource(base);
        second = new Resource(base + 1);
    }
}

public Resource openResource(int id)
{
    return new Resource(id);
}
