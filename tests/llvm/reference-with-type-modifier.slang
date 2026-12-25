//TEST:EXECUTABLE(filecheck=CHECK):

// Checks a field whose type is a counted reference with a type modifier, on both back ends that
// generate host code. The modifier makes the type of the field an attributed type around the
// type of the reference, and the attributed type stays around the pointer that the LLVM route
// makes of the reference. In each case the field holds the only reference to an object, so the
// number of live objects shows that the field keeps the object alive for as long as the holder
// is in use, and gives the object up with the holder.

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

// A COM interface. A reference to it is a `ComPtr` in the IR, which counts the references of
// the object through the methods of the interface.
[COM("6F3A1C58-2D94-4B07-9E61-0C8B5A7D4E13")]
interface ICounter
{
    int next();
}

// A class that implements `ICounter`. A `Counter` value is a class reference, which counts the
// references of the object in the object header, and it converts to a reference to the COM
// interface of the same object.
class Counter : ICounter
{
    int count = 0;
    int next()
    {
        count++;
        return count;
    }
}

// Returns a new string, which is one array object until its last reference is released.
[noinline]
String makeText()
{
    return "made";
}

// A struct whose field is a reference to a COM interface with a type modifier.
struct InterfaceHolder
{
    unorm ICounter counter;
    int tag;
}

// A struct whose field is a class reference with a type modifier.
struct ObjectHolder
{
    unorm Counter counter;
    int tag;
}

// A struct whose field is a string with a type modifier. A string is a reference to an array
// object, the third kind of counted reference.
struct TextHolder
{
    unorm String text;
    int tag;
}

// Each of the three functions below returns a holder whose field is the only reference to a
// new object, so the object lives exactly as long as the holder does.
[noinline]
InterfaceHolder holdInterface()
{
    InterfaceHolder holder;
    holder.counter = new Counter();
    holder.tag = 1;
    return holder;
}

[noinline]
ObjectHolder holdObject()
{
    ObjectHolder holder;
    holder.counter = new Counter();
    holder.tag = 2;
    return holder;
}

[noinline]
TextHolder holdText()
{
    TextHolder holder;
    holder.text = makeText();
    holder.tag = 3;
    return holder;
}

// Each case prints the live count while the holder is still in use, which is one only if the
// field keeps the object alive, and uses the holder afterwards.
void testInterface()
{
    InterfaceHolder holder = holdInterface();
    printf("interface: live %d\n", int(liveObjectCount()));

    // The case reads only `tag`, because the compiler cannot call a method through a value of
    // type `unorm ICounter` yet.
    printf("tag %d\n", holder.tag);
}

void testObject()
{
    ObjectHolder holder = holdObject();
    printf("object: live %d\n", int(liveObjectCount()));
    int first = holder.counter.next();
    int second = holder.counter.next();
    printf("next %d %d, tag %d\n", first, second, holder.tag);
}

void testText()
{
    TextHolder holder = holdText();
    printf("text: live %d\n", int(liveObjectCount()));
    printf("length %d, tag %d\n", holder.text.length, holder.tag);
}

export __extern_cpp int main()
{
    // `main` returns 0, and the process ends with that value.
    // CHECK: result code = 0
    // CHECK: interface: live 1
    // CHECK-NEXT: tag 1
    // CHECK-NEXT: live 0
    testInterface();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: object: live 1
    // CHECK-NEXT: next 1 2, tag 2
    // CHECK-NEXT: live 0
    testObject();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: text: live 1
    // CHECK-NEXT: length 4, tag 3
    // CHECK-NEXT: live 0
    testText();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
