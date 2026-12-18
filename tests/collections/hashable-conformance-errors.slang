//TEST:SIMPLE(diag=CHECK):-experimental-feature

// Checks the errors for a conformance to `IHashable` that the compiler cannot provide the
// methods of, and for a class that declares a conformance: `IHashable` is marked
// `[ValueTypeOnly]`, because every class has a conformance already. `IHashable` is an alias of
// `__IHashable` in the core module, which is the name that a diagnostic gives the interface.

import slang.collections;

struct Plain
{
    int x;
}

// The compiler makes the methods from the fields, so the type of every field has to conform.
struct Holder : IHashable
{
    int id;
    Plain plain;
//CHECK:  ^^^^^ cannot provide 'isIdenticalTo' for 'Holder' because the type of a field does not conform to '__IHashable'
//CHECK:  ^^^^^ the type 'Plain' of field 'plain' does not conform to '__IHashable'; make it conform, or declare 'isIdenticalTo' in 'Holder'
//CHECK:  ^^^^^ cannot provide 'getHashCode' for 'Holder' because the type of a field does not conform to '__IHashable'
//CHECK:  ^^^^^ the type 'Plain' of field 'plain' does not conform to '__IHashable'; make it conform, or declare 'getHashCode' in 'Holder'
}

// The same holds when an extension declares the conformance.
struct Wrapper
{
    Plain plain;
//CHECK:  ^^^^^ cannot provide 'isIdenticalTo' for 'Wrapper' because the type of a field does not conform to '__IHashable'
//CHECK:  ^^^^^ the type 'Plain' of field 'plain' does not conform to '__IHashable'; make it conform, or declare 'isIdenticalTo' in 'Wrapper'
//CHECK:  ^^^^^ cannot provide 'getHashCode' for 'Wrapper' because the type of a field does not conform to '__IHashable'
//CHECK:  ^^^^^ the type 'Plain' of field 'plain' does not conform to '__IHashable'; make it conform, or declare 'getHashCode' in 'Wrapper'
}

extension Wrapper : IHashable
{
}

// A struct that declares the methods itself needs nothing of its fields.
struct Manual : IHashable
{
    Plain plain;
    bool isIdenticalTo(Manual other) { return plain.x == other.plain.x; }
    HashCode getHashCode() { return plain.x.getHashCode(); }
}

struct Base
{
    int a;
}

// The fields of a base struct are not fields of the struct, so the compiler declines.
struct Derived : Base, IHashable
//CHECK:         ^^^^ warning E30816
/*CHECK:
       ^^^^^^^ cannot provide 'isIdenticalTo' for a struct that inherits from another struct
       ^^^^^^^ the compiler cannot provide 'isIdenticalTo' for 'Derived' because it inherits from 'Base'; declare 'isIdenticalTo' in 'Derived'
       ^^^^^^^ cannot provide 'getHashCode' for a struct that inherits from another struct
       ^^^^^^^ the compiler cannot provide 'getHashCode' for 'Derived' because it inherits from 'Base'; declare 'getHashCode' in 'Derived'
*/
{
    int b;
}

// The fields of a builtin type do not make up its value, so the compiler provides no methods.
extension SamplerState : IHashable
//CHECK:                 ^^^^^^^^^ missing interface member
//CHECK:                 ^^^^^^^^^ type 'SamplerState' does not provide required interface member 'isIdenticalTo'
//CHECK:                 ^^^^^^^^^ missing interface member
//CHECK:                 ^^^^^^^^^ type 'SamplerState' does not provide required interface member 'getHashCode'
//CHECK: see interface requirement declaration of 'isIdenticalTo'
//CHECK: see interface requirement declaration of 'getHashCode'
{
}

class Thing : IHashable
//CHECK:      ^^^^^^^^^ a class type cannot declare a conformance to '__IHashable'
//CHECK:      ^^^^^^^^^ '__IHashable' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
    int value;
}

class Other
{
    int value;
}

extension Other : IHashable
//CHECK:          ^^^^^^^^^ a class type cannot declare a conformance to '__IHashable'
//CHECK:          ^^^^^^^^^ '__IHashable' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
}

// An interface that inherits from `IHashable` would give a class the same second conformance.
interface IKey : IHashable
{
}

class Indirect : IKey
//CHECK:         ^^^^ a class type cannot declare a conformance to '__IHashable'
//CHECK:         ^^^^ '__IHashable' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
    int value;
    HashCode getHashCode() { return HashCode(value); }
    bool isIdenticalTo(Indirect other) { return value == other.value; }
}

// A class is a key type without any declaration.
int accepted(Dictionary<Other, int> dictionary, Other key, Manual manual)
{
    return dictionary.count + int(manual.getHashCode());
}
