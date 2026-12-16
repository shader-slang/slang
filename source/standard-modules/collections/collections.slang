/**
Experimental containers for host code.

The module holds the storage that containers are built from: `RuntimeArrayObject<T>`, an array
on the heap, and `__isUniquelyReferenced`, which tells a container whether it may write to its
array in place.

@remarks Importers must enable experimental features. An array object is on the heap, which
only host C++ code has today.

@remarks A *precondition* of an operation is a condition that has to be true when the operation
begins. No operation checks its preconditions, and the behavior of a program that performs an
operation whose precondition is false is undefined. An operation whose comment states no
precondition has none.
*/
[ExperimentalModule]
module collections;

/// An array on the heap whose number of elements is fixed when it is allocated. Library
/// containers, such as a list that grows, use it as their storage. A value of this type is a
/// counted reference to the array, like a value of any other class.
__generic<T>
__intrinsic_type(RuntimeArrayObject)
public class RuntimeArrayObject
{
    /// Allocate an array with `count` elements. Every element starts out as all zero bits, so
    /// a reference in an element is null. The program ends with an error message when `count`
    /// is negative.
    __intrinsic_op(allocRuntimeArrayObject)
    public __init(int count);

    /// Return the number of elements.
    __intrinsic_op(getRuntimeArrayObjectCount)
    public int getCount();

    /// The element at `index`.
    ///
    /// Precondition: `index` is at least zero and less than the number of elements.
    public __subscript(int index) -> T
    {
        __intrinsic_op(getRuntimeArrayObjectElementPtr)
        ref;
    }

    /// Return a pointer to the element at `index`, which a native function can read and write
    /// the elements from `index` on through. The elements are adjacent in memory.
    ///
    /// The pointer is valid while the array object exists. A reference that the program does
    /// not use again can be released before the end of its scope, so a program that keeps the
    /// pointer uses the array after its last use of the pointer.
    ///
    /// Precondition: `index` is at least zero and at most the number of elements.
    __intrinsic_op(getRuntimeArrayObjectElementPtr)
    public Ptr<T> getElementPointer(int index);
}

/// Return whether the variable or field `reference` holds the only reference to its object, in
/// which case the code that owns `reference` may change the object in place without any other
/// code seeing the change. A container with value semantics copies its array before a write
/// when the result is false. The result is false when `reference` is `none`.
///
/// `T` is a counted reference type: a class, which includes `RuntimeArrayObject`, a COM
/// interface, or an `Optional` of one of those. Every other type is an error. The object behind
/// a COM interface counts its references itself, so the result for one is what that object
/// reports. A call states a COM interface `I` explicitly, as in
/// `__isUniquelyReferenced<I>(variable)`, because `T` is not inferred from an argument whose
/// type is an interface.
__generic<T>
__intrinsic_op(isUniquelyReferenced)
[require(cpu_host_cpp)]
public bool __isUniquelyReferenced(__ref T reference);
