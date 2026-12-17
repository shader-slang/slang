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
/// arguments of `printf`. A message with one number passes zero for `second`.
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
    /// a reference in an element is null. An allocation with a negative `count` ends the
    /// program with an error message. The compiler removes an allocation whose array the
    /// program never uses, and such an allocation reports nothing.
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

    /// Return a pointer to the element at `index`.
    __intrinsic_op(getRuntimeArrayObjectElementPtr)
    private Ptr<T> _getElementPointer(int index);

    /// Add one reference to the array object.
    __intrinsic_op(retain)
    private void _retain();

    /// Pin the array object and return a pointer to its first element, which native code can
    /// read and write the elements through. The elements are adjacent in memory. The pointer
    /// of an array object without elements gives access to no element.
    ///
    /// The pointer is valid while the array object is pinned. A pinned array object stays
    /// alive even when the program holds no reference to it, and every call of `pin` needs one
    /// call of `unpin`: an array object that stays pinned is never freed. A pin counts as a
    /// reference, so `__isUniquelyReferenced` is false for a pinned array object.
    public Ptr<T> pin()
    {
        // The pin is a reference that no variable holds. The compiler releases the reference
        // in a variable after the last use that it can see, and it does not see a use through
        // a pointer that the program has cast or stored, which is why a pointer to an element
        // is only handed out together with a reference of its own.
        _retain();
        return _getElementPointer(0);
    }

    /// End one pin of the array object, which stays pinned while a call of `pin` has no
    /// matching call of `unpin`.
    ///
    /// Precondition: the array object is pinned.
    __intrinsic_op(release)
    public void unpin();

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
/// A loop of the form `for (x in list)` visits the elements in the order of their indices.
///
/// @remarks A list is not safe to use from more than one thread, and neither are a list and a
/// copy of it, because the two can share one array.
[require(cpu_host_cpp)]
public struct ArrayList<T> : IRWArray<T>, IEnumerable<T>
{
    /// The array that holds the elements, or `none` for a list without an array, which has no
    /// elements. The elements of the list are the first `_count` elements of the array, and
    /// the elements after them are all zero bits.
    private Optional<RuntimeArrayObject<T>> _buffer = none;

    private int _count = 0;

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
    /// This rule covers the whole time of the operation and not only its beginning, so it is
    /// not a precondition.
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
        // `take` leaves the element that it moves out as all zero bits, so each assignment
        // writes to an element that holds nothing, and no reference count changes.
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

    /// Lend the elements to `body` for the time of one call: call `body` with a pointer to the
    /// first element and with `count`, and return what `body` returns. `body` can read and
    /// write the elements through the pointer and pass it to a native function. The elements
    /// are adjacent in memory, and the pointer is valid until `body` returns.
    ///
    /// The call holds the elements while `body` runs, and the list is empty meanwhile: its
    /// `count` is zero, and a copy of it has no elements. The list holds the elements again
    /// when `body` returns. The program ends with an error message when the list is not empty
    /// at that time, because the program added elements to it or assigned a list with
    /// elements to it while `body` ran.
    ///
    /// The list gets an array of its own before `body` runs, so a copy that was made earlier
    /// keeps its elements. A `body` that refers to the list captures such a copy.
    [mutating]
    public TResult lendElementPointer<TResult, TFunc : IFunc<TResult, Ptr<T>, int>>(TFunc body)
    {
        _makeUniqueWithCapacity(_count);

        // We move the array out of the list for the time `body` runs, so that the pointer is
        // the only way to the elements. A copy of the list that the program makes meanwhile
        // shares nothing with the array, and an operation that modifies the list gives it
        // another array, which leaves the pointer valid.
        Optional<RuntimeArrayObject<T>> lentBuffer = _buffer;
        let lentCount = _count;
        _buffer = none;
        _count = 0;
        // `_makeUniqueWithCapacity` gave the list an array, also when the list is empty, so
        // `lentBuffer` has a value. The array stays pinned while `body` has the pointer.
        let pointer = lentBuffer.value.pin();
        defer
        {
            lentBuffer.value.unpin();
            // Elements that the program gave the list meanwhile would be lost here.
            if (_count != 0)
            {
                _fail(
                    "`ArrayList` was modified during `lendElementPointer`: its `count` is %d when the call returns, and the list has to be empty then",
                    _count,
                    0);
            }
            _buffer = lentBuffer;
            _count = lentCount;
        }
        return body(pointer, lentCount);
    }

    /// The iterator of a list, which produces the elements in the order of their indices.
    public struct Iterator : IIterator<T>
    {
        /// A copy of the list that the iterator was made from. The copy shares the array of
        /// that list, and a list that is modified while a copy shares its array gets an array
        /// of its own, so the iterator keeps the elements that it was made with.
        internal ArrayList<T> _list;

        /// The index of the element that `next` returns, or the count of the list when no
        /// element is left.
        internal int _index = 0;

        internal __init(ArrayList<T> list) { _list = list; }

        /// Return the next element of the list, or `none` when the iterator has produced every
        /// element.
        [mutating]
        public Optional<T> next()
        {
            if (_index >= _list.count)
                return none;
            _index++;
            return _list[_index - 1];
        }
    }

    /// Return an iterator that produces the elements that the list has at the time of the
    /// call. A modification of the list afterwards does not change what the iterator produces,
    /// so a loop `for (x in list)` can modify `list`. The list shares its array with the
    /// iterator, as with any copy, so the first modification of the list during the loop
    /// copies the elements.
    public Iterator makeIterator() { return Iterator(this); }

    /// Give the list an array that no other list shares and that has room for at least
    /// `minimumCapacity` elements. The list has an array afterwards, also when it is empty.
    [mutating]
    private void _makeUniqueWithCapacity(int minimumCapacity)
    {
        // An operation that writes to the array, or that hands out a location in it, calls
        // this function first, so that the write does not show in a copy of the list. An
        // operation that needs no more room, such as `removeLast`, passes `_count`. `clear`
        // does not call it, because it writes to the array only when no other list shares it.
        let isUnique = __isUniquelyReferenced(_buffer);
        let oldCapacity = capacity;
        if (isUnique && minimumCapacity <= oldCapacity)
            return;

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
