//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type -xslang -experimental-feature
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute -experimental-feature

// Checks a `ref` accessor with a body in a compute shader, on the targets whose functions can
// return an address. The accessor returns the address of a part of its `this`, so its result
// is in the address space of the variable that the caller passes. The pass that specializes
// address spaces for Metal learns this when it processes the accessor, and then processes the
// caller once more.

struct Cell
{
    int stored;
    int parts[2];

    property int value
    {
        get { return stored; }

        [mutating]
        ref { return stored; }
    }

    __subscript(int index) -> int
    {
        get { return parts[index]; }

        [mutating]
        ref { return parts[index]; }
    }
}

// METAL: int thread* Cell_value_ref_{{[0-9]+}}(Cell_{{[0-9]+}} thread* [[THIS:[a-zA-Z0-9_]+]])
// METAL: return &[[THIS]]->stored_{{[0-9]+}};

void addTen(inout int number)
{
    number += 10;
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    Cell cell;
    cell.stored = 1;
    cell.parts[0] = 2;
    cell.parts[1] = 3;

    cell.value = 13;
    // CHECK: 13
    outputBuffer[0] = cell.stored;

    cell.value += 2;
    addTen(cell.value);
    // CHECK-NEXT: 25
    outputBuffer[1] = cell.value;

    cell[1] = 7;
    addTen(cell[0]);
    // CHECK-NEXT: 12
    outputBuffer[2] = cell.parts[0];
    // CHECK-NEXT: 7
    outputBuffer[3] = cell.parts[1];
}
