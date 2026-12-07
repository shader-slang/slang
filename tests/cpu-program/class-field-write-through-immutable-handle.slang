//TEST:EXECUTABLE:

// A class-typed value refers to an object, so a field reached through it is writable even when
// the handle itself is immutable: a `let` binding, the `this` of an ordinary method or of an
// extension method, and the `this` of a property or subscript setter. The `this` of a
// differentiable method has a `no_diff` modified class type, which still names the object.

class Counter
{
    int value;

    __init(int v) { value = v; }

    void add(int delta) { value += delta; }

    void setThroughThis(int v) { this.value = v; }

    [Differentiable]
    float countAndScale(float x)
    {
        this.value += 1;
        return x * 2.0f;
    }

    property int doubled
    {
        get { return value * 2; }
        set { this.value = newValue / 2; }
    }

    __subscript(int index) -> int
    {
        get { return value + index; }
        set { value = newValue - index; }
    }
}

extension Counter
{
    void reset() { value = 0; }
}

export __extern_cpp int main()
{
    let counter = new Counter(0);
    counter.value = 1;
    printf("let binding: %d\n", counter.value);
    counter.add(2);
    printf("method: %d\n", counter.value);
    counter.setThroughThis(10);
    printf("method through this: %d\n", counter.value);
    counter.doubled = 40;
    printf("property setter: %d\n", counter.value);
    counter[5] = 12;
    printf("subscript setter: %d\n", counter.value);
    counter.reset();
    printf("extension method: %d\n", counter.value);
    float scaled = counter.countAndScale(1.5f);
    printf("differentiable method: %d %d\n", counter.value, int(scaled));
    return 0;
}
