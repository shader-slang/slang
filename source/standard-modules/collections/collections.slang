/**
Experimental containers for host code.

A container of this module is a value, like a value of a builtin type: a copy of a container has
its own elements, and a change to either leaves the other alone. A copy takes constant time,
because the copies share their arrays on the heap until one of them is changed.

@remarks Importers must enable experimental features. The containers keep their elements on the
heap, which only host C++ code has today, so every container requires the capability
`cpu_host_cpp`.

@remarks An operation states what it requires of its arguments, such as an index being in range.
A program that is compiled with debug information (`-g`) checks these requirements and ends with
an error message when one does not hold. A program without debug information does not check
them, and its behavior is undefined when one does not hold.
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

/// End the program with an error when `condition` is false and the program is compiled with
/// debug information. `format` is the message, in which `%d` stands for `first` and then for
/// `second`.
[ForceInline]
internal void _debugCheck(bool condition, NativeString format, int first = 0, int second = 0)
{
    // We inline the check so that the compiler removes it from a program without debug
    // information, together with the code that computes `condition`.
    if (__isDebugInfoEnabled() && !condition)
        _fail(format, first, second);
}

/// A list of `T` that grows as elements are added.
///
/// An index is valid when it is at least zero and below `getCount()`.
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

    /// The element at `index`, which must be valid.
    public __subscript(int index) -> T
    {
        get
        {
            _checkIndex(
                index,
                "`ArrayList` was read at index %d, which is out of range for count %d");
            return _buffer.value[index];
        }
        set
        {
            _checkIndex(
                index,
                "`ArrayList` was written at index %d, which is out of range for count %d");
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
    /// is `getCount()`. `index` must be valid or `getCount()`.
    [mutating]
    public void insert(int index, T value)
    {
        _debugCheck(
            index >= 0 && index <= _count,
            "`ArrayList.insert` was called with index %d, which is out of range for count %d",
            index,
            _count);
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
        _debugCheck(_count > 0, "`ArrayList.removeLast` was called on an empty list");
        _makeUniqueWithCapacity(_count);
        _count--;
        return _buffer.value.take(_count);
    }

    /// Remove the element at `index`, which must be valid, and return it. The elements after
    /// it move down by one.
    [mutating]
    public T removeAt(int index)
    {
        _checkIndex(
            index,
            "`ArrayList.removeAt` was called with index %d, which is out of range for count %d");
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

    /// Check that `index` is valid, in a program that is compiled with debug information.
    /// `format` is the message of the operation, as `_debugCheck` takes it.
    [ForceInline]
    private void _checkIndex(int index, NativeString format)
    {
        _debugCheck(index >= 0 && index < _count, format, index, _count);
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

/// A type whose values can be the keys of a `Dictionary`.
public interface IHashable
{
    /// Return whether `this` and `other` are the same key.
    bool equals(This other);

    /// Return a number that is the same for any two values that are equal.
    uint getHashCode();
}

/// Return a hash code for the bits of `value`.
internal uint _hashBits(uint64_t value)
{
    // The table of a dictionary uses the low bits of a hash code, so values that differ only
    // in their high bits, or only by a multiple of the table size, need hash codes that differ
    // in the low bits. We mix the bits with the finalizer of MurmurHash3.
    uint64_t bits = value;
    bits ^= bits >> 33;
    bits *= 0xff51afd7ed558ccdULL;
    bits ^= bits >> 33;
    bits *= 0xc4ceb9fe1a85ec53ULL;
    bits ^= bits >> 33;
    return uint(bits);
}

/// Every builtin integer type can be a key. Two integers are the same key when they are equal.
public extension<T : __BuiltinIntegerType> T : IHashable
{
    public bool equals(T other) { return this == other; }
    public uint getHashCode() { return _hashBits(this.toUInt64()); }
}

/// A string can be a key. Two strings are the same key when they hold the same bytes.
[require(cpu_host_cpp)]
public extension String : IHashable
{
    public bool equals(String other)
    {
        let length = getLength();
        if (length != other.getLength())
            return false;
        let bytes = (uint8_t*)NativeString(this).getBuffer();
        let otherBytes = (uint8_t*)NativeString(other).getBuffer();
        for (int64_t i = 0; i < length; i++)
        {
            if (bytes[i] != otherBytes[i])
                return false;
        }
        return true;
    }

    public uint getHashCode()
    {
        // The hash code is the FNV-1a hash of the bytes.
        let length = getLength();
        let bytes = (uint8_t*)NativeString(this).getBuffer();
        uint hash = 2166136261u;
        for (int64_t i = 0; i < length; i++)
        {
            hash ^= uint(bytes[i]);
            hash *= 16777619u;
        }
        return hash;
    }
}

/// A table that maps keys of type `K` to values of type `V`.
///
/// The entries are numbered from zero to `getCount() - 1`, which is how code visits all of
/// them. A new entry gets the next number, and removing an entry gives its number to the
/// entry that had the last one.
[require(cpu_host_cpp)]
public struct Dictionary<K : IHashable, V>
{
    /// The entries: element `i` of the three lists is the key, the value and the hash code of
    /// the key of entry `i`. The dictionary is copied on write because these lists are.
    private ArrayList<K> _keys = ArrayList<K>();
    private ArrayList<V> _values = ArrayList<V>();
    private ArrayList<uint> _hashes = ArrayList<uint>();

    /// The hash table, whose number of slots is zero or a power of two. A slot holds zero when
    /// it is free, and otherwise the number of an entry plus one. The slot of an entry is the
    /// first free one that `_insertSlot` found when it walked the slots from the home slot of
    /// the key, which is `hash & (slot count - 1)`, wrapping around at the end. At least a
    /// quarter of the slots are free, so every such walk ends.
    private ArrayList<int> _slots = ArrayList<int>();

    /// Create an empty dictionary.
    public __init() {}

    /// Return the number of entries.
    public int getCount() { return _keys.getCount(); }

    /// Return the key of entry `index`, which must be at least zero and below `getCount()`.
    public K getKey(int index)
    {
        _checkEntryNumber(
            index,
            "`Dictionary.getKey` was called with entry %d, which is out of range for count %d");
        return _keys[index];
    }

    /// Return the value of entry `index`, which must be at least zero and below `getCount()`.
    public V getValue(int index)
    {
        _checkEntryNumber(
            index,
            "`Dictionary.getValue` was called with entry %d, which is out of range for count %d");
        return _values[index];
    }

    /// Return whether the dictionary has an entry for `key`.
    public bool containsKey(K key) { return _findEntry(key, key.getHashCode()) >= 0; }

    /// Return the value of `key`, or `none` when the dictionary has no entry for `key`.
    public Optional<V> tryGetValue(K key)
    {
        let entry = _findEntry(key, key.getHashCode());
        if (entry < 0)
            return none;
        return _values[entry];
    }

    /// The value of `key`. Reading it requires that the dictionary has an entry for `key`, and
    /// writing it adds an entry when there is none.
    public __subscript(K key) -> V
    {
        get
        {
            let entry = _findEntry(key, key.getHashCode());
            _debugCheck(entry >= 0, "`Dictionary` was read at a key that it has no entry for");
            return _values[entry];
        }
        set
        {
            let hash = key.getHashCode();
            let entry = _findEntry(key, hash);
            if (entry >= 0)
            {
                _values[entry] = newValue;
                return;
            }

            // The table doubles when the new entry would leave less than a quarter of the
            // slots free.
            let slotCount = _slots.getCount();
            if ((getCount() + 1) * 4 > slotCount * 3)
                _rebuildSlots(slotCount == 0 ? 8 : slotCount * 2);
            _insertSlot(hash, getCount());
            _keys.add(key);
            _values.add(newValue);
            _hashes.add(hash);
        }
    }

    /// Remove the entry of `key`, and return whether there was one.
    [mutating]
    public bool remove(K key)
    {
        let hash = key.getHashCode();
        let entry = _findEntry(key, hash);
        if (entry < 0)
            return false;
        _freeSlot(hash, entry);

        // The entry with the last number takes the number of the removed one, so that the
        // numbers stay without gaps.
        let last = getCount() - 1;
        if (entry == last)
        {
            _keys.removeLast();
            _values.removeLast();
            _hashes.removeLast();
            return true;
        }
        let lastHash = _hashes.removeLast();
        let mask = _slots.getCount() - 1;
        int slot = int(lastHash & uint(mask));
        while (_slots[slot] != last + 1)
            slot = (slot + 1) & mask;
        _slots[slot] = entry + 1;
        _keys[entry] = _keys.removeLast();
        _values[entry] = _values.removeLast();
        _hashes[entry] = lastHash;
        return true;
    }

    /// Remove all entries.
    [mutating]
    public void clear()
    {
        _keys.clear();
        _values.clear();
        _hashes.clear();
        _slots.clear();
    }

    /// Check that `index` is the number of an entry, in a program that is compiled with debug
    /// information. `format` is the message of the operation, as `_debugCheck` takes it.
    [ForceInline]
    private void _checkEntryNumber(int index, NativeString format)
    {
        _debugCheck(index >= 0 && index < getCount(), format, index, getCount());
    }

    /// Return the number of the entry of `key`, whose hash code is `hash`, or -1 when there is
    /// none.
    private int _findEntry(K key, uint hash)
    {
        let slotCount = _slots.getCount();
        if (slotCount == 0)
            return -1;
        let mask = slotCount - 1;
        int slot = int(hash & uint(mask));
        for (;;)
        {
            let entry = _slots[slot] - 1;
            if (entry < 0)
                return -1;
            if (_hashes[entry] == hash && _keys[entry].equals(key))
                return entry;
            slot = (slot + 1) & mask;
        }
    }

    /// Put entry `entry`, whose key has the hash code `hash`, into the first free slot at or
    /// after the home slot of the key.
    [mutating]
    private void _insertSlot(uint hash, int entry)
    {
        let mask = _slots.getCount() - 1;
        int slot = int(hash & uint(mask));
        while (_slots[slot] != 0)
            slot = (slot + 1) & mask;
        _slots[slot] = entry + 1;
    }

    /// Replace the table with one of `slotCount` slots that holds every entry.
    [mutating]
    private void _rebuildSlots(int slotCount)
    {
        var slots = ArrayList<int>();
        slots.reserve(slotCount);
        for (int i = 0; i < slotCount; i++)
            slots.add(0);
        _slots = slots;
        for (int entry = 0; entry < _hashes.getCount(); entry++)
            _insertSlot(_hashes[entry], entry);
    }

    /// Free the slot of entry `entry`, whose key has the hash code `hash`.
    [mutating]
    private void _freeSlot(uint hash, int entry)
    {
        let mask = _slots.getCount() - 1;
        int free = int(hash & uint(mask));
        while (_slots[free] != entry + 1)
            free = (free + 1) & mask;

        // A lookup walks from the home slot of its key to the first free slot, so a free slot
        // must not lie between the home slot of an entry and the slot of that entry. We walk
        // the slots that follow the freed one up to the next free slot, and move back into
        // the gap every entry whose home slot is not cyclically between the gap and its slot.
        // The slot it leaves is the new gap.
        int slot = free;
        for (;;)
        {
            slot = (slot + 1) & mask;
            let occupant = _slots[slot];
            if (occupant == 0)
                break;
            let home = int(_hashes[occupant - 1] & uint(mask));
            let isHomeAfterGap =
                free <= slot ? (free < home && home <= slot) : (free < home || home <= slot);
            if (isHomeAfterGap)
                continue;
            _slots[free] = occupant;
            free = slot;
        }
        _slots[free] = 0;
    }
}
