//TEST:SIMPLE(filecheck=OUT,exit-code=2): -no-codegen
//TEST:SIMPLE(filecheck=READ,exit-code=2): -no-codegen -DREAD_OTHER
//TEST:SIMPLE: -no-codegen -DREAD_WRITTEN
//TEST:SIMPLE(filecheck=PATH): -no-codegen -validate-ir -dump-ir -DASSIGN_BOTH

// Both paths end in the same key for Box.item. Definite assignment must
// track pair.left.item and pair.right.item independently.
// A Counter field needs an initialized class reference.
class Counter
{
    int value;
    __init(int n) { value = n; }
}

// Both sides of the pair share this declaration of item.
struct Box<T> { T item; }

// The two boxes have separate initialization paths despite sharing the item key.
struct Pair
{
    Box<Counter> left;
    Box<Counter> right;
}

#if defined(READ_OTHER)
int readOther(Counter value)
{
    Pair pair;
    pair.left.item = value;
    return pair.right.item.value;
}
// READ: error[E41046]
// READ: variable 'pair.right.item'

#elif defined(READ_WRITTEN)
// Assigning the whole left box initializes its item. Reading that item
// must not require the right box to be initialized.
int readWritten(Box<Counter> value)
{
    Pair pair;
    pair.left = value;
    return pair.left.item.value;
}

#else
void fill(out Pair pair, Counter a, Counter b)
{
    pair.left.item = a;
#ifdef ASSIGN_BOTH
    pair.right.item = b;
#endif
}
// OUT: error[E41042]
// OUT: out parameter 'pair.right.item'

// Check the paths on the output and follow each input to its own store.
// PATH: {{^}}### LOWER-TO-IR:
// PATH-LABEL: {{^}}func %fill
// PATH-DAG: [HoldsClassReference(%left, %item)]
// PATH-DAG: [HoldsClassReference(%right, %item)]
// PATH: param [[PAIR:%[^ ]+]] : OutParam(
// PATH: param [[A:%[^ ]+]] : ClassRef(%Counter)
// PATH: param [[B:%[^ ]+]] : ClassRef(%Counter)
// PATH: let [[LEFT:%[^ ]+]] : {{.*}} = get_field_addr([[PAIR]], %left)
// PATH: let [[L:%[^ ]+]] : {{.*}} = get_field_addr([[LEFT]], %item)
// PATH: store([[L]], [[A]])
// PATH: let [[RIGHT:%[^ ]+]] : {{.*}} = get_field_addr([[PAIR]], %right)
// PATH: let [[R:%[^ ]+]] : {{.*}} = get_field_addr([[RIGHT]], %item)
// PATH: store([[R]], [[B]])
// PATH-LABEL: }
#endif
