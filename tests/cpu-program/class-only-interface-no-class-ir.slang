//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease

// Checks that the references to objects are counted in a program that declares no class. Such a
// program holds a value of a class-only interface type where an exported function receives one
// from its caller.

struct Holder
{
    IClass object;
    int tag;
}

// A function returns a reference that its caller owns, so it retains its parameter, which it
// only borrows.
//
// IR-LABEL: nameHint("identity")
// IR: param [[X:%x[0-9]*]]{{.*}}: ObjectRef
// IR-NEXT: retain([[X]])
// IR-NEXT: return_val([[X]])
export __extern_cpp IClass identity(IClass x)
{
    return x;
}

// A store gives the field a reference of its own and releases the one that the field held.
//
// IR-LABEL: nameHint("keep")
// IR: param [[Y:%x[0-9]*]]{{.*}}: ObjectRef
// IR: retain([[Y]])
// IR: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ObjectRef{{.*}}= load(
// IR: store({{.*}}, [[Y]])
// IR: release([[OLD]])
export __extern_cpp void keep(inout Holder holder, IClass x)
{
    holder.object = x;
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}
