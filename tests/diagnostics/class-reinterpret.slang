//TEST:SIMPLE(diag=CHECK): -no-codegen

// A `reinterpret` gives the bytes of a value another type. A value of a class type or of a
// class-only interface type is a reference to an object, and a `reinterpret` of it would give
// the reference a class that its object does not have, so the compiler rejects the call.

interface IShape : IClass
{
    int sides();
}

class First : IShape
{
    int value = 1;
    int sides() { return 3; }
}

class Second
{
    int value = 2;
}

struct Plain
{
    int64_t bits;
}

int test()
{
    First first = new First();

    Second second = reinterpret<Second>(first);
//CHECK:                               ^ `reinterpret` cannot convert a reference to an object
//CHECK:                               ^ `reinterpret` cannot convert type 'First' to type 'Second': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    IShape shape = reinterpret<IShape>(second);
//CHECK:                              ^ `reinterpret` cannot convert a reference to an object
//CHECK:                              ^ `reinterpret` cannot convert type 'Second' to type 'IShape': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    First downcast = reinterpret<First>(shape);
//CHECK:                               ^ `reinterpret` cannot convert a reference to an object
//CHECK:                               ^ `reinterpret` cannot convert type 'IShape' to type 'First': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    Plain fromShape = reinterpret<Plain>(shape);
//CHECK:                                ^ `reinterpret` cannot convert a reference to an object
//CHECK:                                ^ `reinterpret` cannot convert type 'IShape' to type 'Plain': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    Plain plain = reinterpret<Plain>(first);
//CHECK:                            ^ `reinterpret` cannot convert a reference to an object
//CHECK:                            ^ `reinterpret` cannot convert type 'First' to type 'Plain': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    Second fromPlain = reinterpret<Second>(plain);
//CHECK:                                  ^ `reinterpret` cannot convert a reference to an object
//CHECK:                                  ^ `reinterpret` cannot convert type 'Plain' to type 'Second': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    // A `reinterpret` to the class type that the value already has changes nothing, and is
    // allowed.
    First same = reinterpret<First>(first);

    // Only a class type has this exception. The same call for a class-only interface type is an
    // error.
    IShape sameShape = reinterpret<IShape>(shape);
//CHECK:                                  ^ `reinterpret` cannot convert a reference to an object
//CHECK:                                  ^ `reinterpret` cannot convert type 'IShape' to type 'IShape': a value of a class type or of a class-only interface type is a reference to an object, and `reinterpret` gives the bytes of a value another type

    return second.value + shape.sides() + downcast.value + int(fromShape.bits) + int(plain.bits) +
        fromPlain.value + same.value + sameShape.sides();
}
