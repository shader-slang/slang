//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple i686-unknown-linux-gnu -O3

// A dynamically dispatched struct with a pointer field followed by another field, on a target
// with 4-byte pointers. The pointer takes one slot of the packed value, so the field after it
// is stored in the next slot.

interface INamed
{
    NativeString getName();
    int getId();
}

struct Named : INamed
{
    NativeString name;
    int id;

    NativeString getName() { return name; }
    int getId() { return id; }
}

struct Plain : INamed
{
    int id;

    NativeString getName() { return "plain"; }
    int getId() { return id; }
}

INamed pick(int which, NativeString name)
{
    if (which == 0)
    {
        Named named;
        named.name = name;
        named.id = 7;
        return named;
    }
    Plain plain;
    plain.id = 1;
    return plain;
}

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    // LLVM folds the packing in `pick` and the unpacking in the dispatched calls, so `main`
    // returns 107 when both fields of `Named` come back as they were stored.
    // CHECK-LABEL: @main(
    // CHECK: ret i32 107
    INamed named = pick(0, argv[0]);
    bool isSameName = named.getName().getBuffer() == argv[0].getBuffer();
    return named.getId() + (isSameName ? 100 : 0);
}
