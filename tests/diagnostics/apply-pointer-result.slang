//TEST:SIMPLE(diag=CHECK): -experimental-feature

struct Slot : IDifferentiablePtrType
{
    typealias Differential = Slot;
    uint index;
}

Slot view(Slot x) { return x; }

struct Context
{
    void operator()(__none_t unused) {}
}

// The application must carry the gradient destination as well as the primal slot.
__func_extension __apply(view)(DifferentialPtrPair<Slot> x) -> Tuple<Slot, Context>
{
    return makeTuple(x.p, Context());
}

//CHECK: incorrect __apply result type
//CHECK: expected '__apply' to return 'Tuple<DifferentialPtrPair<Slot>, Context>', got 'Tuple<Slot, Context>'
