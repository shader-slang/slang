//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen
//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen -DCLASS_FIRST
//TEST:SIMPLE(filecheck=FIELD): -no-codegen -validate-ir -dump-ir -DASSIGN
//TEST:SIMPLE(filecheck=FIELD): -no-codegen -validate-ir -dump-ir -DASSIGN -DCLASS_FIRST
//TEST:SIMPLE(filecheck=UNASSIGNED,exit-code=2): -no-codegen -DLOCAL
//TEST:SIMPLE(filecheck=UNASSIGNED,exit-code=2): -no-codegen -DLOCAL -DCLASS_FIRST
//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen -DSEPARATE
//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen -DSEPARATE -DCLASS_FIRST

// Lowering shares a class-reference cache across the module. Seeing Box<int>
// first must never suppress definite assignment checks for Box<Counter>.
// A Counter field needs an initialized class reference.
class Counter
{
    int value;
    __init(int n) { value = n; }
}

// Box<int> and Box<Counter> must keep distinct classifications in either query order.
struct Box<T> { T item; }

#if defined(LOCAL)
int readLocal()
{
#ifdef CLASS_FIRST
    Box<Counter> box;
    Box<int> plain;
#else
    Box<int> plain;
    Box<Counter> box;
#endif
    plain.item = 1;
    return box.item.value;
}

// UNASSIGNED: error[E41046]
// UNASSIGNED: variable 'box.item'

#elif defined(SEPARATE)
// A lookup in one function must not affect a later function.
#ifdef CLASS_FIRST
void fill(out Box<Counter> box) {}
void fillInt(out Box<int> plain) { plain.item = 1; }
#else
void fillInt(out Box<int> plain) { plain.item = 1; }
void fill(out Box<Counter> box) {}
#endif

#else
#ifdef CLASS_FIRST
void fill(out Box<Counter> box, out Box<int> plain, Counter value)
#else
void fill(out Box<int> plain, out Box<Counter> box, Counter value)
#endif
{
    plain.item = 1;
#ifdef ASSIGN
    box.item = value;
#endif
}
#endif

// MISSING: error[E41042]
// MISSING: out parameter 'box.item'

// With both fields assigned, check that the annotation belongs to the class
// box in either order and that its field receives the supplied reference.
// FIELD: {{^}}### LOWER-TO-IR:
// FIELD-LABEL: {{^}}func %fill
// FIELD: [HoldsClassReference(%item)]
// FIELD-NOT: param
// FIELD: param [[BOX:%[^ ]+]] : OutParam({{.*}}ClassRef(%Counter)
// FIELD: param [[VALUE:%[^ ]+]] : ClassRef(%Counter)
// FIELD: [[ADDR:%[^ ]+]] : Ptr(ClassRef(%Counter)) = get_field_addr([[BOX]], %item)
// FIELD: store([[ADDR]], [[VALUE]])
// FIELD-LABEL: }
