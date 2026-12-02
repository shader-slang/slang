//TEST:EXECUTABLE:

// A subscript that returns a class reference gives access to the object it refers to. Writing a
// field of that object, as in `slots[0].value = 10`, reads the reference through the getter and
// writes the object; it does not assign a new reference back through the setter.

class Counter
{
    int value;

    __init(int v) { value = v; }
}

struct Slots
{
    Counter first;
    Counter second;

    __subscript(int i)->Counter
    {
        get { return i == 0 ? first : second; }
        set
        {
            printf("setter called\n");
            if (i == 0)
                first = newValue;
            else
                second = newValue;
        }
    }
}

export __extern_cpp int main()
{
    Slots slots;
    slots.first = new Counter(1);
    slots.second = new Counter(2);
    Counter alias = slots.first;

    slots[0].value = 10;
    slots[1].value += 5;

    printf("first through alias: %d\n", alias.value);
    printf("second: %d\n", slots.second.value);
    return 0;
}
