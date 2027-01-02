//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that a module which imports a class with a deinitializer runs it. The importing
// module cannot name the deinitializer; it releases its references, and the destroy function
// of the module that defines the class does the rest. `ResourcePair` declares no deinitializer
// and holds two objects that do, so a variable of that type lives to the end of its scope too.

import "class-deinit-module";

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

[noinline]
void testImportedClass()
{
    let opened = openResource(1);
    let created = new Resource(2);
    let pair = new ResourcePair(3);
    printf("  work %d %d %d\n", opened.id, created.id, pair.first.id);
}

export __extern_cpp int main()
{
    printf("imported class\n");
    testImportedClass();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
