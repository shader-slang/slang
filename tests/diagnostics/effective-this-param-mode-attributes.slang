//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

[mutating]
/*CHECK:
 ^^^^^^^^ receiver-mode specifier requires an instance receiver
 ^^^^^^^^ receiver-mode specifier 'mutating' is only allowed on an instance member that has a `this` parameter.
*/
void freeFunction() {}

struct Value
{
    int value;

    [constref]
    /*CHECK:
     ^^^^^^^^ receiver-mode specifier requires an instance receiver
     ^^^^^^^^ receiver-mode specifier 'constref' is only allowed on an instance member that has a `this` parameter.
    */
    static void staticMethod() {}

    [__ref]
    /*CHECK:
     ^^^^^ receiver-mode specifier requires an instance receiver
     ^^^^^ receiver-mode specifier '__ref' is only allowed on an instance member that has a `this` parameter.
    */
    __init() {}

    [mutating]
    [constref]
    /*CHECK:
     ^^^^^^^^ duplicate modifier
     ^^^^^^^^ modifier 'constref' is redundant or conflicting with existing modifier 'mutating'
    */
    void conflictingReceiverModes()
    {
        // Error recovery uses the first specifier, so the receiver remains mutating.
        value = 0;
    }
}

// h-slang keeps legacy class receiver attributes as no-ops on the by-value handle.
class Reference
{
    static const int elementCount = 4;

    [mutating]
    void method(int[this.elementCount] values) {}

    [constref]
    void borrowedMethod() {}

    [__ref]
    void referenceMethod() {}
}

class ReferenceWithSetters
{
    int storage;

    property int throughExplicitThis
    {
        get { return storage; }
        set(int newValue) { this.storage = newValue; }
    }

    property int throughLookup
    {
        get { return storage; }
        set(int newValue) { storage = newValue; }
    }

    __subscript(int index) -> int
    {
        get { return storage; }
        set(int newValue)
        {
            this.storage = newValue;
            storage = newValue;
        }
    }
}

void useClassSetters()
{
    let instance = new ReferenceWithSetters();
    instance.throughExplicitThis = 1;
    instance.throughLookup = 2;
    instance[0] = 3;
}
