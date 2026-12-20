//TEST:EXECUTABLE(filecheck=CHECK):

// Checks a field whose type is a counted reference with a type modifier, on both back ends that
// generate host code. The modifier makes the type of the field an attributed type around the
// type of the reference, and the attributed type stays around the pointer that the LLVM route
// makes of the reference. Each case stores a reference in such a field, and `main` prints the
// number of objects that are alive after each case, which must be zero.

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

[COM("6F3A1C58-2D94-4B07-9E61-0C8B5A7D4E13")]
interface ICounter
{
    int next();
}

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

struct InterfaceHolder
{
    unorm ICounter counter;
    int tag;
}

struct ObjectHolder
{
    unorm Counter counter;
    int tag;
}

struct TextHolder
{
    unorm String text;
    int tag;
}

[noinline]
InterfaceHolder holdInterface(ICounter counter)
{
    InterfaceHolder holder;
    holder.counter = counter;
    holder.tag = 1;
    return holder;
}

[noinline]
ObjectHolder holdObject(Counter counter)
{
    ObjectHolder holder;
    holder.counter = counter;
    holder.tag = 2;
    return holder;
}

[noinline]
TextHolder holdText(String text)
{
    TextHolder holder;
    holder.text = text;
    holder.tag = 3;
    return holder;
}

// Each case prints the live count while the holder and the reference it was made from are still
// in use, and uses both afterwards, so that neither has been released at that point.
void testInterface()
{
    ICounter counter = new Counter();
    InterfaceHolder holder = holdInterface(counter);
    printf("interface: live %d\n", int(liveObjectCount()));
    printf("%d %d\n", counter.next(), holder.tag);
}

void testObject()
{
    Counter counter = new Counter();
    ObjectHolder holder = holdObject(counter);
    printf("object: live %d\n", int(liveObjectCount()));
    printf("%d %d\n", counter.next(), holder.tag);
}

void testText()
{
    String text = makeText();
    TextHolder holder = holdText(text);
    printf("text: live %d\n", int(liveObjectCount()));
    printf("%d %d\n", text.length, holder.tag);
}

export __extern_cpp int main()
{
    // `main` returns 0, and the process ends with that value.
    // CHECK: result code = 0
    // CHECK: interface: live 1
    // CHECK-NEXT: 1 1
    // CHECK-NEXT: live 0
    testInterface();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: object: live 1
    // CHECK-NEXT: 1 2
    // CHECK-NEXT: live 0
    testObject();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: text: live 1
    // CHECK-NEXT: 4 3
    // CHECK-NEXT: live 0
    testText();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
