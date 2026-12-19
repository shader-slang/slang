//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks the error for a deinitializer that leaves a reference to `this` behind. The object
// is about to be freed, so the reference would dangle; the program ends with an error instead,
// after the output that it has produced so far. Destroying the object stops there: its fields
// are not released, and no code of the program runs any more.

class Resource
{
    int id;

    __init(int i)
    {
        id = i;
    }

    __deinit
    {
        printf("not reached: the fields of the object are not released\n");
    }
}

class Registered
{
    int id;
    Resource resource;

    __init(int i)
    {
        id = i;
        resource = new Resource(i);
    }

    __deinit
    {
        printf("deinit %d\n", id);
        gLastDestroyed = this;
    }
}

static Optional<Registered> gLastDestroyed = none;

[noinline]
void useRegistered()
{
    let registered = new Registered(1);
    printf("work\n");
}

export __extern_cpp int main()
{
    useRegistered();
    printf("not reached\n");
    return 0;
}
