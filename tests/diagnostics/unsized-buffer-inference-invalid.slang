//TEST:SIMPLE(diag=CHECK): -target hlsl

void write<T>(__UnsizedRWStructuredBuffer<T> value) {}
/*CHECK:
     ^^^^^ see declaration of func write<T> -> void
*/
void sized<T>(StructuredBuffer<T> value) {}
/*CHECK:
     ^^^^^ see declaration of func sized<T> -> void
*/
void borrow<T>(__ref __UnsizedStructuredBuffer<T> value) {}
/*CHECK:
     ^^^^^^ see declaration of func borrow<T> -> void
*/
void assign<T>(out __UnsizedStructuredBuffer<T> value);
/*CHECK:
     ^^^^^^ see declaration of func assign<T> -> void
*/
void scalar<T>(__UnsizedStructuredBuffer<T, ScalarDataLayout> value) {}

void invalid(StructuredBuffer<uint> input, __UnsizedStructuredBuffer<uint> view)
{
    write(input);
//CHECK: ^ E30439
//CHECK: ^ could not infer generic argument for parameter 'T'
    sized(view);
//CHECK: ^ E30439
//CHECK: ^ could not infer generic argument for parameter 'T'
    borrow(input);
//CHECK:  ^ E30439
//CHECK:  ^ could not infer generic argument for parameter 'T'
    assign(input);
//CHECK:  ^ E30439
//CHECK:  ^ could not infer generic argument for parameter 'T'
    scalar(input);
//CHECK:   ^^^^^ E30019
//CHECK:   ^^^^^ expected an expression of type '__UnsizedStructuredBuffer<uint, ScalarDataLayout>', got 'StructuredBuffer<uint, DefaultDataLayout>'
}

struct Box<T>
{
    T value;

    __implicit_conversion(100)
    __init<U>(Box<U> other) { this = {}; }
}

struct Plain<T> { T value; }
struct Tag { int id; }

void nested<T>(Box<__UnsizedStructuredBuffer<T>> value) {}
void plain<T>(Plain<__UnsizedStructuredBuffer<T>> value) {}
void tagged<T>(Box<__UnsizedStructuredBuffer<T>> value, T tag) {}
/*CHECK:
     ^^^^^^ see declaration of func tagged<T> -> void
*/

void checkNested(Box<StructuredBuffer<uint>> box, Plain<StructuredBuffer<uint>> other, Tag tag)
{
    // Matching the inner buffer types infers uint. Only Box provides an outer conversion.
    nested(box);
    plain(other);
//CHECK:  ^^^^^ E30019
//CHECK:  ^^^^^ expected an expression of type 'Plain<__UnsizedStructuredBuffer<uint, DefaultDataLayout>>'

    // Explicit specialization leaves the conversion to Box. Inference also sees uint.
    tagged<Tag>(box, tag);
    tagged(box, tag);
//CHECK:  ^ E30442
//CHECK:  ^ cannot deduce generic argument for 'T': conflicting requirements 'uint' and 'Tag'
}

struct UserView<T>
{
    __implicit_conversion(100)
    __init(StructuredBuffer<T> input) {}
}
void userView<T>(UserView<T> view) {}
/*CHECK:
     ^^^^^^^^ see declaration of func userView<T> -> void
*/

void checkScope(StructuredBuffer<uint> input)
{
    userView<uint>(input);
    userView(input);
//CHECK:    ^ E30439
//CHECK:    ^ could not infer generic argument for parameter 'T'
}

// The reference overload would be cheaper, but discarding the length creates
// a temporary. The value overload must remain callable.
struct Fallback
{
    __implicit_conversion(850)
    __init(StructuredBuffer<uint> input) {}
}
void selectView<T>(__ref __UnsizedStructuredBuffer<T> value) {}
void selectView(Fallback value) {}

void checkFallback(StructuredBuffer<uint> input)
{
    selectView(input);
//CHECK:       ^^^^^ E30081
//CHECK:       ^^^^^ implicit conversion from 'StructuredBuffer<uint, DefaultDataLayout>' to 'Fallback' is not recommended
}
