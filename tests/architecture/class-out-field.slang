//TEST:SIMPLE(filecheck=FIELD): -no-codegen -validate-ir -dump-ir -DDIRECT
//TEST:SIMPLE(filecheck=FIELD): -no-codegen -validate-ir -dump-ir
//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen -DOMIT_WRITE -DDIRECT
//TEST:SIMPLE(filecheck=MISSING,exit-code=2): -no-codegen -DOMIT_WRITE

// Definite assignment must recognize the same write whether the field is declared
// as Counter or acquires that type through generic substitution.
// A Counter field needs an initialized class reference.
class Counter
{
    int value;
    __init(int initial) { value = initial; }
}

#ifdef DIRECT
// This is the non-generic control for the write to Box<Counter>.
struct Container { Counter item; }
#else
// Substituting Counter for T gives item the same assignment requirement as Container.item.
struct Box<T> { T item; }
typealias Container = Box<Counter>;
#endif

void fill(out Container box, Counter value)
{
#ifndef OMIT_WRITE
    box.item = value;
#endif
}

// Lowering marks the field path that definite assignment tracks. Check the
// annotation as well as the store so that both spellings describe the same field.
// FIELD: {{^}}### LOWER-TO-IR:
// FIELD-LABEL: {{^}}func %fill
// FIELD: [HoldsClassReference(%item)]
// FIELD: param [[BOX:%[^ ]+]] : OutParam(
// FIELD: param [[VALUE:%[^ ]+]] :
// FIELD: let [[ADDR:%[^ ]+]] : {{.*}} = get_field_addr([[BOX]], %item)
// FIELD: store([[ADDR]], [[VALUE]])
// FIELD-LABEL: }

// Both forms must diagnose the unassigned class reference when we omit the write.
// MISSING: error[E41042]
// MISSING: out parameter 'box.item'
