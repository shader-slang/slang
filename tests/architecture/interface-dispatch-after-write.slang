//TEST:EXECUTABLE:
//TEST:SIMPLE(filecheck=LOWER): -no-codegen -validate-ir -dump-ir
//TEST:SIMPLE(filecheck=FOLDED): -target host-cpp -whole-program -g0 -dump-ir-after specializeModule
//TEST:SIMPLE(filecheck=STORED): -target host-cpp -whole-program -g3 -dump-ir-after specializeModule

// Each call must use the current value's data and implementation together. The two
// implementations have identical storage, so a stale method gives the wrong sign even
// when the load reads the new magnitude. A copy made before the write keeps both.
interface IReading
{
    int read();
}

// Read the stored magnitude unchanged.
struct Positive : IReading
{
    int magnitude;
    int read() { return magnitude; }
}

// Use the same layout as Positive but negate the magnitude on read.
struct Negative : IReading
{
    int magnitude;
    int read() { return -magnitude; }
}

// Select Negative for negative inputs and Positive otherwise. Both store the magnitude.
[noinline]
IReading makeReading(int value)
{
    if (value < 0)
        return Negative(-value);
    return Positive(value);
}

[noinline]
void replace(out IReading reading, int value)
{
    reading = makeReading(value);
}

[noinline]
void flip(inout IReading reading)
{
    reading = makeReading(-reading.read());
}

// Print the reading before and after assignment and the value of the saved copy.
void checkDirect()
{
    IReading reading = makeReading(3);
    let saved = reading;
    int before = reading.read();
    reading = makeReading(-5);
    printf("direct %d %d saved %d\n", before, reading.read(), saved.read());
}

// Print the original reading and the results of same-type and different-type out writes.
void checkOut()
{
    IReading reading = makeReading(3);
    int before = reading.read();
    replace(reading, 5);
    int sameType = reading.read();
    replace(reading, -7);
    printf("out %d %d %d\n", before, sameType, reading.read());
}

// After the second write the magnitude and the method both change. The call
// must use a payload and witness obtained from the updated storage.
// LOWER: {{^}}### LOWER-TO-IR:
// LOWER-LABEL: {{^}}func %checkOut
// LOWER: call %replace([[SLOT:%[^,]+]], -7 : Int)
// LOWER: [[VALUE:%[^ ]+]] : %IReading = load([[SLOT]])
// LOWER: [[DATA:%[^ ]+]] : {{.*}} = extractExistentialValue([[VALUE]])
// LOWER: [[RECEIVER:%[^ ]+]] : %IReading = load([[SLOT]])
// LOWER: [[WITNESS:%[^ ]+]] : {{.*}} = extractExistentialWitnessTable([[RECEIVER]])
// LOWER: [[METHOD:%[^ ]+]] : {{.*}} = lookupWitness([[WITNESS]],
// LOWER: = call [[METHOD]]([[DATA]])
// LOWER-LABEL: }

// Print the reading before and after flipping its sign through an inout parameter.
void checkInOut()
{
    IReading reading = makeReading(-3);
    int before = reading.read();
    flip(reading);
    printf("inout %d %d\n", before, reading.read());
}

// Print the original slot before and after writing through its pointer.
void checkAlias()
{
    IReading reading = makeReading(3);
    int before = reading.read();
    IReading* alias = __getAddress(reading);
    *alias = makeReading(-5);
    printf("alias %d %d\n", before, reading.read());
}

// Without debug info the alias folds away. The tag and payload must both
// come from the replacement. A stale tag would select Positive.read.
// FOLDED: {{^}}### AFTER specializeModule:
// FOLDED-LABEL: {{^}}func %checkAlias
// FOLDED: [[NEW:%[^ ]+]] : {{.*}} = call %makeReading(-5 : Int)
// FOLDED-DAG: [[DATA:%[^ ]+]] : {{.*}} = GetValueFromTaggedUnion([[NEW]])
// FOLDED-DAG: [[TAG:%[^ ]+]] : {{.*}} = GetTagFromTaggedUnion([[NEW]])
// FOLDED: = call {{%[^(]+}}([[TAG]], [[DATA]])
// FOLDED-LABEL: }

// With full debug info the variable stays in memory. Both loads used for
// dispatch must read the slot after the store through the alias.
// STORED: {{^}}### AFTER specializeModule:
// STORED-LABEL: {{^}}func %checkAlias
// STORED: [[NEW:%[^ ]+]] : {{.*}} = call %makeReading(-5 : Int)
// STORED: store([[SLOT:%[^,]+]], [[NEW]])
// STORED: [[VALUE:%[^ ]+]] : {{.*}} = load([[SLOT]])
// STORED: [[DATA:%[^ ]+]] : {{.*}} = GetValueFromTaggedUnion([[VALUE]])
// STORED: [[RECEIVER:%[^ ]+]] : {{.*}} = load([[SLOT]])
// STORED: [[TAG:%[^ ]+]] : {{.*}} = GetTagFromTaggedUnion([[RECEIVER]])
// STORED: = call {{%[^(]+}}([[TAG]], [[DATA]])
// STORED-LABEL: }

// Print the initial reading and the value at each iteration before replacing it.
void checkLoop()
{
    IReading reading = makeReading(3);
    printf("loop %d", reading.read());
    // The same call site observes a different implementation on the second iteration.
    for (int i = 0; i < 2; ++i)
    {
        printf(" %d", reading.read());
        reading = makeReading(-5);
    }
    printf("\n");
}

export __extern_cpp int main()
{
    checkDirect();
    checkOut();
    checkInOut();
    checkAlias();
    checkLoop();
    return 0;
}
