// A method of a COM interface is an entry of the virtual table of an object, and a call
// passes that object as `this`. A static method has no object, so a COM interface cannot
// declare one. A static constant is not a method and stays allowed.

//TEST:SIMPLE(diag=CHECK): -target spirv

[COM("00000000-0000-0000-0000-000000000001")]
interface ICOMWithStaticMethod
{
    static int getCount();
//CHECK:       ^^^^^^^^ E31129
//CHECK:       ^^^^^^^^ static method not allowed in a [COM] interface
    static int sizeOf<T>(T value);
//CHECK:       ^^^^^^ E31129
//CHECK:       ^^^^^^ static method not allowed in a [COM] interface
    static const int kLimit;
    float getValue();
}
