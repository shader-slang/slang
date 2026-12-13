//TEST:SIMPLE(diag=CHECK): -no-codegen

// Checks that a pointer to a class-only interface type is an error wherever the pointer type
// is written. A declaration that comes before the interface is checked before the bases of the
// interface are, and the bases are what makes the interface class-only.

void before(IShape* shape) {}
//CHECK:          ^ pointer to managed resource invalid
//CHECK:          ^ pointer to a managed resource is invalid, use `NativeRef<T>` instead

interface IShape : IClass
{
    float area();
}

void after(IShape* shape) {}
//CHECK:         ^ pointer to managed resource invalid
//CHECK:         ^ pointer to a managed resource is invalid, use `NativeRef<T>` instead

// A pointer to an ordinary interface type is valid, also where the interface names the pointer
// among its own bases.
interface IWrapper<T>
{
}

void beforePlain(IPlain* plain) {}

interface IPlain : IWrapper<IPlain*>
{
    int viaPointer(IPlain* other);
}

void afterPlain(IPlain* plain) {}

// Nothing refers to the interfaces below before their bases are checked, so the base that names
// the pointer is the first to ask whether the interface is class-only.
interface IPlainAlone : IWrapper<IPlainAlone*>
{
}

// A type that conforms to the interface, so that the interface is used.
struct PlainImpl : IPlainAlone
{
}

// The type argument of a base is checked twice, so the error is reported twice.
interface IShapeAlone : IWrapper<IShapeAlone*>, IClass
//CHECK:                                    ^ pointer to managed resource invalid
//CHECK:                                    ^ pointer to a managed resource is invalid, use `NativeRef<T>` instead
//CHECK:                                    ^ pointer to managed resource invalid
//CHECK:                                    ^ pointer to a managed resource is invalid, use `NativeRef<T>` instead
{
}
