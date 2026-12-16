/**
Experimental containers for host code.

A container of this module is a value, like a value of a builtin type: a copy of a container has
its own elements, and modifying either leaves the other alone. A copy takes constant time,
because the copies share one array on the heap until one of them is modified.

The module also declares the storage that its containers are built from: `RuntimeArrayObject<T>`,
an array on the heap, and `__isUniquelyReferenced`, which tells a container whether it may write
to its array in place. An array object is a reference and not a value: a copy of the reference
refers to the same elements.

@remarks Importers must enable experimental features. The containers keep their elements on the
heap, which only host C++ code has today, so every container requires the capability
`cpu_host_cpp`.

@remarks A *precondition* of an operation is a condition that has to be true when the operation
begins. No operation checks its preconditions, and the behavior of a program that performs an
operation whose precondition is false is undefined. An operation whose comment states no
precondition has none.
*/
[ExperimentalModule]
module collections;

/// End the program with an error message, which `format`, `first` and `second` give like the
/// arguments of `printf`.
[require(cpu_host_cpp)]
internal void _fail(NativeString format, int first, int second)
{
    __intrinsic_asm "slang_endProgramWithError($0, $1, $2)";
}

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

    /// Move the element at `index` out of the array: return its value and leave the element
    /// as all zero bits, so that the element holds no reference afterwards.
    ///
    /// Precondition: `index` is at least zero and less than the number of elements.
    __intrinsic_op(takeRuntimeArrayObjectElement)
    public T take(int index);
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

/// A list of `T` that grows as elements are appended.
///
/// An *index* of a list is at least zero and less than `count`.
///
/// @remarks A list is not safe to use from more than one thread, and neither are a list and a
/// copy of it, because the two can share one array.
[require(cpu_host_cpp)]
public struct ArrayList<T> : IRWArray<T>
{
    /// The array that holds the elements, or `none` as long as the list never held one.
    /// The elements of the list are the first `_count` elements of the array, and the
    /// elements after them are all zero bits.
    private Optional<RuntimeArrayObject<T>> _buffer = none;

    private int _count = 0;

    /// Whether a call of `withElementPointer` on this list is in progress. The code that the
    /// call runs has a pointer into the array of the list, so the list has to keep that array
    /// until the call returns.
    private bool _isLent = false;

    /// Create an empty list.
    public __init() {}

    /// The number of elements.
    public property int count
    {
        get { return _count; }
    }

    /// Return `count`. `IRWArray<T>` declares this method, and the list has it so that generic
    /// code for arrays accepts a list.
    public int getCount() { return _count; }

    /// The number of elements that the array of the list has room for. It is at least `count`.
    /// A list that shares its array with a copy gets an array of its own when it is modified,
    /// and that array can have another capacity.
    public property int capacity
    {
        get
        {
            if (let buffer = _buffer)
                return buffer.getCount();
            return 0;
        }
    }

    /// The element at `index`.
    ///
    /// Reading gives a copy of the element. An assignment to the element or to a part of it,
    /// a `[mutating]` method that is called on it, and a `ref` or `inout` parameter that it is
    /// passed to modify the element inside the list. While such an operation is in progress,
    /// the program must not copy the list, assign to it, or call a `[mutating]` method on it.
    ///
    /// Precondition: `index` is an index of the list.
    public __subscript(int index) -> T
    {
        get { return _buffer.value[index]; }

        // The subscript has no `set` accessor, because the compiler prefers `set` to `ref`
        // where both exist: `rows[i].append(7)` would then read the row, append to the copy,
        // which copies its elements, and write the copy back.
        [mutating]
        ref
        {
            _makeUniqueWithCapacity(_count);
            return _buffer.value[index];
        }
    }

    /// Add `value` after the last element.
    [mutating]
    public void append(T value)
    {
        _makeUniqueWithCapacity(_count + 1);
        _buffer.value[_count] = value;
        _count++;
    }

    /// Insert `value` before the element at `index`, or after the last element when `index`
    /// is `count`.
    ///
    /// Precondition: `index` is at least zero and at most `count`.
    [mutating]
    public void insert(int index, T value)
    {
        _makeUniqueWithCapacity(_count + 1);
        let buffer = _buffer.value;
        for (int i = _count; i > index; i--)
            buffer[i] = buffer.take(i - 1);
        buffer[index] = value;
        _count++;
    }

    /// Remove the last element and return it.
    ///
    /// Precondition: the list is not empty.
    [mutating]
    public T removeLast()
    {
        _makeUniqueWithCapacity(_count);
        _count--;
        return _buffer.value.take(_count);
    }

    /// Remove the element at `index` and return it. The elements after it move down by one.
    ///
    /// Precondition: `index` is an index of the list.
    [mutating]
    public T removeAt(int index)
    {
        _makeUniqueWithCapacity(_count);
        let buffer = _buffer.value;
        let removed = buffer.take(index);
        _count--;
        for (int i = index; i < _count; i++)
            buffer[i] = buffer.take(i + 1);
        return removed;
    }

    /// Remove all elements.
    [mutating]
    public void clear()
    {
        if (__isUniquelyReferenced(_buffer))
        {
            // The list keeps its array for the elements that are appended next, and the
            // elements give up what they held.
            let buffer = _buffer.value;
            for (int i = 0; i < _count; i++)
                buffer.take(i);
        }
        else
        {
            // The array, if there is one, belongs to the other lists that share it.
            _failIfLent();
            _buffer = none;
        }
        _count = 0;
    }

    /// Make room for at least `minimumCapacity` elements. Appending elements until the list
    /// holds `minimumCapacity` of them then allocates no array, as long as the list is not
    /// copied in between.
    [mutating]
    public void reserve(int minimumCapacity)
    {
        if (minimumCapacity > _count)
            _makeUniqueWithCapacity(minimumCapacity);
    }

    /// Call `body` with a pointer to the first element and with `count`, and return what `body`
    /// returns. `body` can read and write the elements through the pointer and pass it to a
    /// native function. The elements are adjacent in memory, and the pointer is valid until
    /// `body` returns.
    ///
    /// The list is lent to `body` for the time of the call. The program ends with an error
    /// message when it modifies the list while `body` runs, which is when it calls a
    /// `[mutating]` method on the list or assigns to an element of it. It also ends with an
    /// error message when `body` returns and the program has assigned to the list, or still
    /// has a copy of the list that it made while `body` ran.
    ///
    /// The list gets an array of its own before `body` runs, so a copy that was made earlier
    /// keeps its elements. A `body` that refers to the list captures such a copy.
    [mutating]
    public TResult withElementPointer<TResult, TFunc : IFunc<TResult, Ptr<T>, int>>(TFunc body)
    {
        _makeUniqueWithCapacity(_count);

        // We hold a reference to the array while `body` runs. The pointer therefore stays
        // valid whatever the program does to the list, and every operation that modifies the
        // list finds the array shared, where `_failIfLent` ends the program before the
        // operation moves the elements to another array.
        Optional<RuntimeArrayObject<T>> lentBuffer = _buffer;
        let pointer = lentBuffer.value.getElementPointer(0);
        _isLent = true;
        defer
        {
            // An assignment to the list replaces the array and `_isLent` without calling a
            // function of the list, so we find out about it here.
            bool hasLentBuffer = false;
            if (let buffer = _buffer)
                hasLentBuffer = buffer.getElementPointer(0) == pointer;
            if (!hasLentBuffer)
                _fail("`ArrayList` was assigned to during `withElementPointer`", 0, 0);

            // A copy of the list is a copy of `_isLent` as well, which nothing would reset
            // in a copy that outlives the call.
            lentBuffer = none;
            if (!__isUniquelyReferenced(_buffer))
            {
                _fail(
                    "`ArrayList` was copied during `withElementPointer`, and the copy still exists when the call returns",
                    0,
                    0);
            }
            _isLent = false;
        }
        return body(pointer, _count);
    }

    /// End the program with an error when a call of `withElementPointer` on the list is in
    /// progress. An operation calls this function before it gives the list another array,
    /// which is what every modification of a lent list needs, because the call shares the
    /// array.
    private void _failIfLent()
    {
        if (_isLent)
            _fail("`ArrayList` was modified during `withElementPointer`", 0, 0);
    }

    /// Give the list an array that no other list shares and that has room for at least
    /// `minimumCapacity` elements. Every operation that modifies an element calls this
    /// function first.
    [mutating]
    private void _makeUniqueWithCapacity(int minimumCapacity)
    {
        let isUnique = __isUniquelyReferenced(_buffer);
        let oldCapacity = capacity;
        if (isUnique && minimumCapacity <= oldCapacity)
            return;

        _failIfLent();

        // We at least double the capacity when the array is too small, so that appending
        // `n` elements one at a time moves `O(n)` elements in total. A copy that is made only
        // because the array is shared gets the room that was asked for and no more, like a
        // copy that is not deferred.
        int newCapacity = minimumCapacity;
        if (minimumCapacity > oldCapacity)
        {
            newCapacity = oldCapacity * 2;
            if (newCapacity < 4)
                newCapacity = 4;
            if (newCapacity < minimumCapacity)
                newCapacity = minimumCapacity;
        }

        let newBuffer = new RuntimeArrayObject<T>(newCapacity);
        if (let oldBuffer = _buffer)
        {
            if (isUnique)
            {
                // No other list reads the old array, so its elements move to the new one.
                for (int i = 0; i < _count; i++)
                    newBuffer[i] = oldBuffer.take(i);
            }
            else
            {
                for (int i = 0; i < _count; i++)
                    newBuffer[i] = oldBuffer[i];
            }
        }
        _buffer = newBuffer;
    }
}
