//TEST:EXECUTABLE:

// Checks that a module which imports a class destroys its instances with the destroy function
// of the module that defines the class. `Branch` holds a `Leaf`, so destroying a `Branch` here
// has to release its `Leaf`, which only the defining module's destroy function does.

import "class-reference-counting-module";

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

[noinline]
int testImportedClass()
{
    Branch made = makeBranch(4);
    Branch created = new Branch(5);
    return made.leaf.value * 10 + created.leaf.value;
}

export __extern_cpp int main()
{
    printf("imported class: %d\n", testImportedClass());
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
