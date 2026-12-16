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
}

/// Return whether the variable or field `array` holds the only reference to its array, in
/// which case the code that owns `array` may change the elements in place without any other
/// code seeing the change. A container with value semantics copies its array before a write
/// when the result is false.
__generic<T>
__intrinsic_op(isUniquelyReferenced)
public bool __isUniquelyReferenced(__ref RuntimeArrayObject<T> array);

/// Return whether `array` holds the only reference to its array. The result is false when
/// `array` is `none`.
__generic<T>
__intrinsic_op(isUniquelyReferenced)
public bool __isUniquelyReferenced(__ref Optional<RuntimeArrayObject<T>> array);
