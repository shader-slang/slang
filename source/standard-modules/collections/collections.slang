/**
Experimental containers for host code.

A container of this module is a value, like a value of a builtin type: a copy of a container has
its own elements, and a change to either leaves the other alone. A copy takes constant time,
because the copies share one array on the heap until one of them is changed.

@remarks Importers must enable experimental features. The containers keep their elements on the
heap, which only host C++ code has today, so every container requires the capability
`cpu_host_cpp`.
*/
[ExperimentalModule]
module collections;

/// A list of `T` that grows as elements are added.
///
/// An index is valid when it is at least zero and below `getCount()`. An operation that takes
/// an index does not check it.
[require(cpu_host_cpp)]
public struct ArrayList<T> : IRWArray<T>
{
    /// The array that holds the elements, or `none` as long as the list never held one.
    /// The elements of the list are the first `_count` elements of the array, and the
    /// elements after them are all zero bits.
    private Optional<RuntimeArrayObject<T>> _buffer = none;

    private int _count = 0;

    /// Create an empty list.
    public __init() {}

    /// Return the number of elements.
    public int getCount() { return _count; }

    /// Return the number of elements that the list holds before it allocates a larger array.
    public int getCapacity()
    {
        if (let buffer = _buffer)
            return buffer.getCount();
        return 0;
    }

    /// The element at `index`.
    public __subscript(int index) -> T
    {
        get { return _buffer.value[index]; }
        set
        {
            _makeUniqueWithCapacity(_count);
            _buffer.value[index] = newValue;
        }
    }

    /// Add `value` after the last element.
    [mutating]
    public void add(T value)
    {
        _makeUniqueWithCapacity(_count + 1);
        _buffer.value[_count] = value;
        _count++;
    }

    /// Insert `value` before the element at `index`, or after the last element when `index`
    /// is `getCount()`.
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

    /// Remove the last element and return it. The list must not be empty.
    [mutating]
    public T removeLast()
    {
        _makeUniqueWithCapacity(_count);
        _count--;
        return _buffer.value.take(_count);
    }

    /// Remove the element at `index` and return it. The elements after it move down by one.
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
            // The list keeps its array for the elements that are added next, and the elements
            // give up what they held.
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

    /// Make room for at least `capacity` elements, so that the list allocates no further array
    /// until it holds more elements than that, as long as it is not copied in between: a list
    /// that shares its array with a copy allocates one of its own at its next change.
    [mutating]
    public void reserve(int capacity)
    {
        if (capacity > _count)
            _makeUniqueWithCapacity(capacity);
    }

    /// Give the list an array that no other list shares and that has room for at least
    /// `capacity` elements. Every operation that changes an element calls this function first.
    [mutating]
    private void _makeUniqueWithCapacity(int capacity)
    {
        let isUnique = __isUniquelyReferenced(_buffer);
        let oldCapacity = getCapacity();
        if (isUnique && capacity <= oldCapacity)
            return;

        // We at least double the capacity when the array is too small, so that adding `n`
        // elements one at a time moves `O(n)` elements in total. A copy that is made only
        // because the array is shared gets the room that was asked for and no more, like a
        // copy that is not deferred.
        int newCapacity = capacity;
        if (capacity > oldCapacity)
        {
            newCapacity = oldCapacity * 2;
            if (newCapacity < 4)
                newCapacity = 4;
            if (newCapacity < capacity)
                newCapacity = capacity;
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
