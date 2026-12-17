/**
Experimental containers for host code.

A container of this module is a value, like a value of a builtin type: a copy of a container has
its own elements, and modifying either leaves the other alone. A copy takes constant time,
because the copies share their arrays on the heap until one of them is modified.

The module also declares the storage that its containers are built from: `RuntimeArrayObject<T>`,
an array on the heap, and `__isUniquelyReferenced`, which tells a container whether it may write
to its array in place. An array object is a reference and not a value: a copy of the reference
refers to the same elements.

@remarks Importers must enable experimental features. The containers keep their elements on the
heap, which only host C++ code has today, so every container requires the capability
`cpu_host_cpp`.

@remarks A *precondition* of an operation is a condition that has to be true when the operation
begins. A program that is compiled with debug information (`-g`) checks the preconditions of
the operations of a container, and ends with an error message when one is false. A program
without debug information checks no precondition. No program checks the preconditions of
`RuntimeArrayObject<T>`: a container checks before it reaches its array, and a program that
uses an array object itself gets no check. The behavior of a program is undefined when a
precondition that is not checked is false. An operation whose comment states no precondition
has none.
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

/// End the program with an error when `condition` is false and the program is compiled with
/// debug information, and do nothing otherwise. `format` is the message, in which `%d` stands
/// for `first` and then for `second`.
[ForceInline]
internal void _debugCheck(bool condition, NativeString format, int first = 0, int second = 0)
{
    // We inline the check so that the compiler removes it from a program without debug
    // information, together with the code that computes `condition`.
    if (__isDebugInfoEnabled() && !condition)
        _fail(format, first, second);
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
/// @remarks A list is not safe to use from more than one thread, and neither are a list and a
/// copy of it, because the two can share one array.
[require(cpu_host_cpp)]
public struct ArrayList<T> : IRWArray<T>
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
        get
        {
            _checkIndex(
                index,
                "`ArrayList` was read at index %d, which is out of range for count %d");
            return _buffer.value[index];
        }

        // The subscript has no `set` accessor, because the compiler prefers `set` to `ref`
        // where both exist: `rows[i].append(7)` would then read the row, append to the copy,
        // which copies its elements, and write the copy back.
        [mutating]
        ref
        {
            _checkIndex(
                index,
                "`ArrayList` was written at index %d, which is out of range for count %d");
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
        _debugCheck(
            index >= 0 && index <= _count,
            "`ArrayList.insert` was called with index %d, which is out of range for count %d",
            index,
            _count);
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
        _debugCheck(_count > 0, "`ArrayList.removeLast` was called on an empty list");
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

    /// Check that `index` is an index of the list, in a program that is compiled with debug
    /// information. `format` is the message of the operation, in which the first `%d` stands
    /// for `index` and the second for the `count` of the list.
    [ForceInline]
    private void _checkIndex(int index, NativeString format)
    {
        _debugCheck(index >= 0 && index < _count, format, index, _count);
    }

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

/// The type of a hash code, which `getHashCode` of `IHashable` returns and `combineHash`
/// combines.
public typealias HashCode = uint;

/// A type whose values can be the keys of a `Dictionary` and can be searched for in an
/// `ArrayList`.
///
/// Two values are *identical* when `isIdenticalTo` returns `true` for them. Being identical is
/// not the equality of numbers that `==` tests: `0.0` and `-0.0` are equal and not identical,
/// and a `NaN` is identical to itself and equal to no value.
///
/// A struct type conforms when its declaration, or an extension of it, lists `IHashable`. The
/// compiler provides each of the two methods that the struct does not declare: they compare
/// and combine the fields, so the type of every field has to conform. A struct that inherits
/// from another struct declares both methods itself, because the fields of the base are not
/// among its fields. Every class type conforms already, by the identity of the object, and
/// cannot be given another conformance.
///
/// @remarks A conformance that declares the methods itself has to meet three requirements, and
/// the behavior of a dictionary whose key type does not meet them is undefined:
/// `isIdenticalTo` is an equivalence relation, two identical values have the same hash code,
/// and neither result changes for a value while it is a key of a dictionary.
[KnownBuiltin("IHashable")]
public interface IHashable
{
    /// Return whether `this` and `other` are identical.
    [KnownBuiltin("IHashableIsIdenticalTo")]
    bool isIdenticalTo(This other);

    /// Return a hash code that is the same for any two identical values. Which hash code it
    /// is, is unspecified: it can differ between targets and between versions of this
    /// module.
    [KnownBuiltin("IHashableGetHashCode")]
    HashCode getHashCode();
}

/// Return a hash code for the bits of `value`.
internal HashCode _hashBits(uint64_t value)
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
    return HashCode(bits);
}

/// Return a hash code that is computed from two hash codes and that depends on their order.
/// The `getHashCode` that the compiler provides for a struct combines the hash codes of the
/// fields with this function, and a struct that declares `getHashCode` itself can do the same.
[KnownBuiltin("CombineHash")]
public HashCode combineHash(HashCode first, HashCode second)
{
    return _hashBits((uint64_t(first) << 32) | uint64_t(second));
}

/// Return whether `first` and `second` are identical by the conformance of `T` to `IHashable`.
/// The `isIdenticalTo` that the compiler provides for a struct compares each field with this
/// function, so that a method of the same name that the type of a field declares apart from
/// its conformance is not called. The function is public because that method is a part of the
/// module that declares the struct.
[KnownBuiltin("IsIdenticalByConformance")]
public bool __isIdenticalByConformance<T : IHashable>(T first, T second)
{
    return first.isIdenticalTo(second);
}

/// Return the hash code of `value` by the conformance of `T` to `IHashable`. The `getHashCode`
/// that the compiler provides for a struct hashes each field with this function.
[KnownBuiltin("HashCodeByConformance")]
public HashCode __hashCodeByConformance<T : IHashable>(T value)
{
    return value.getHashCode();
}

/// Two integers are identical when they are equal.
public extension<T : __BuiltinIntegerType> T : IHashable
{
    public bool isIdenticalTo(T other) { return this == other; }
    public HashCode getHashCode() { return _hashBits(this.toUInt64()); }
}

/// Two `bool` values are identical when they are equal.
public extension bool : IHashable
{
    public bool isIdenticalTo(bool other) { return this == other; }
    public HashCode getHashCode() { return _hashBits(this ? 1 : 0); }
}

/// Two floating-point values are identical when they have the same bits: `0.0` and `-0.0` are
/// not identical, a `NaN` is identical to itself, and two `NaN` values with different bits are
/// not identical.
public extension float : IHashable
{
    public bool isIdenticalTo(float other) { return bit_cast<uint>(this) == bit_cast<uint>(other); }
    public HashCode getHashCode() { return _hashBits(bit_cast<uint>(this)); }
}

/// Two `double` values are identical when they have the same bits, as two `float` values are.
public extension double : IHashable
{
    public bool isIdenticalTo(double other)
    {
        return bit_cast<uint64_t>(this) == bit_cast<uint64_t>(other);
    }
    public HashCode getHashCode() { return _hashBits(bit_cast<uint64_t>(this)); }
}

/// Two `half` values are identical when they have the same bits, as two `float` values are.
public extension half : IHashable
{
    public bool isIdenticalTo(half other)
    {
        return bit_cast<uint16_t>(this) == bit_cast<uint16_t>(other);
    }
    public HashCode getHashCode() { return _hashBits(bit_cast<uint16_t>(this)); }
}

/// Two values of an enum type are identical when their underlying integer values are equal.
public extension<T : __EnumType> T : IHashable
{
    public bool isIdenticalTo(T other) { return uint64_t(this) == uint64_t(other); }
    public HashCode getHashCode() { return _hashBits(uint64_t(this)); }
}

/// Two vectors are identical when their elements at each index are identical.
public extension<T : IHashable, let N : int> vector<T, N> : IHashable
{
    public bool isIdenticalTo(vector<T, N> other)
    {
        for (int i = 0; i < N; i++)
        {
            if (!this[i].isIdenticalTo(other[i]))
                return false;
        }
        return true;
    }

    public HashCode getHashCode()
    {
        HashCode hash = HashCode(N);
        for (int i = 0; i < N; i++)
            hash = combineHash(hash, this[i].getHashCode());
        return hash;
    }
}

/// Two matrices are identical when their rows at each index are identical.
public extension<T : IHashable, let R : int, let C : int, let L : MatrixLayoutMode>
    matrix<T, R, C, L> : IHashable
{
    public bool isIdenticalTo(matrix<T, R, C, L> other)
    {
        for (int i = 0; i < R; i++)
        {
            if (!this[i].isIdenticalTo(other[i]))
                return false;
        }
        return true;
    }

    public HashCode getHashCode()
    {
        HashCode hash = HashCode(R);
        for (int i = 0; i < R; i++)
            hash = combineHash(hash, this[i].getHashCode());
        return hash;
    }
}

/// Two arrays are identical when their elements at each index are identical.
public extension<T : IHashable, let N : int> Array<T, N> : IHashable
{
    public bool isIdenticalTo(Array<T, N> other)
    {
        for (int i = 0; i < N; i++)
        {
            if (!this[i].isIdenticalTo(other[i]))
                return false;
        }
        return true;
    }

    public HashCode getHashCode()
    {
        HashCode hash = HashCode(N);
        for (int i = 0; i < N; i++)
            hash = combineHash(hash, this[i].getHashCode());
        return hash;
    }
}

/// Clear `result` unless `first` and `second` are identical. The conformance of a tuple calls
/// this function once for each element.
internal void _accumulateIdentical<T : IHashable>(inout bool result, T first, T second)
{
    if (result)
        result = first.isIdenticalTo(second);
}

/// Combine the hash code of `value` into `hash`. The conformance of a tuple calls this
/// function once for each element.
internal void _accumulateHash<T : IHashable>(inout HashCode hash, T value)
{
    hash = combineHash(hash, value.getHashCode());
}

/// Two tuples are identical when their elements at each position are identical.
public extension<each T : IHashable> Tuple<T> : IHashable
{
    public bool isIdenticalTo(Tuple<T> other)
    {
        bool result = true;
        expand _accumulateIdentical(result, each this, each other);
        return result;
    }

    public HashCode getHashCode()
    {
        HashCode hash = 0;
        expand _accumulateHash(hash, each this);
        return hash;
    }
}

/// Two optional values are identical when both are `none`, or when both hold a value and the
/// two values are identical.
public extension<T : IHashable> Optional<T> : IHashable
{
    public bool isIdenticalTo(Optional<T> other)
    {
        if (let value = this)
        {
            if (let otherValue = other)
                return value.isIdenticalTo(otherValue);
            return false;
        }
        return !other.hasValue;
    }

    public HashCode getHashCode()
    {
        if (let value = this)
            return combineHash(1, value.getHashCode());
        return 0;
    }
}

/// Two pointers are identical when they hold the same address. What they point to has no part
/// in it.
public extension<T, let access : Access, let addrSpace : AddressSpace, L : IBufferDataLayout>
    Ptr<T, access, addrSpace, L> : IHashable
{
    public bool isIdenticalTo(Ptr<T, access, addrSpace, L> other) { return this == other; }
    public HashCode getHashCode() { return _hashBits(uint64_t(this)); }
}

/// Two strings are identical when they hold the same bytes.
[require(cpu_host_cpp)]
public extension String : IHashable
{
    public bool isIdenticalTo(String other)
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

    public HashCode getHashCode()
    {
        // The hash code is the FNV-1a hash of the bytes.
        let length = getLength();
        let bytes = (uint8_t*)NativeString(this).getBuffer();
        HashCode hash = 2166136261u;
        for (int64_t i = 0; i < length; i++)
        {
            hash ^= HashCode(bytes[i]);
            hash *= 16777619u;
        }
        return hash;
    }
}

/// Return the address of the object that `object` refers to.
__intrinsic_op(CastPtrToInt)
internal uint64_t _getObjectAddress<T : __ClassType>(T object);

/// Two references to objects are identical when they refer to the same object. The hash code
/// of a reference does not depend on the state of the object.
[require(cpu_host_cpp)]
public extension<T : __ClassType> T : IHashable
{
    public bool isIdenticalTo(T other)
    {
        return _getObjectAddress(this) == _getObjectAddress(other);
    }
    public HashCode getHashCode() { return _hashBits(_getObjectAddress(this)); }
}

/// Two lists are identical when they have the same number of elements and their elements at
/// each index are identical. Their capacities have no part in it.
[require(cpu_host_cpp)]
public extension<T : IHashable> ArrayList<T> : IHashable
{
    /// Return the lowest index of an element that is identical to `value`, or `none` when the
    /// list has no such element.
    public Optional<int> indexOf(T value)
    {
        let elementCount = count;
        for (int i = 0; i < elementCount; i++)
        {
            if (this[i].isIdenticalTo(value))
                return i;
        }
        return none;
    }

    /// Return the highest index of an element that is identical to `value`, or `none` when
    /// the list has no such element.
    public Optional<int> lastIndexOf(T value)
    {
        for (int i = count - 1; i >= 0; i--)
        {
            if (this[i].isIdenticalTo(value))
                return i;
        }
        return none;
    }

    public bool isIdenticalTo(ArrayList<T> other)
    {
        let elementCount = count;
        if (elementCount != other.count)
            return false;
        for (int i = 0; i < elementCount; i++)
        {
            if (!this[i].isIdenticalTo(other[i]))
                return false;
        }
        return true;
    }

    public HashCode getHashCode()
    {
        let elementCount = count;
        HashCode hash = HashCode(elementCount);
        for (int i = 0; i < elementCount; i++)
            hash = combineHash(hash, this[i].getHashCode());
        return hash;
    }
}

/// A table that maps keys of type `K` to values of type `V`. No two entries have identical
/// keys.
///
/// The entries are in the order in which they were added, and they are numbered from zero in
/// that order: a new entry is the last one, and removing an entry moves the entries after it
/// down by one. `keys[i]` and `values[i]` are the key and the value of entry `i`.
///
/// @remarks The conformance of `K` has to meet the requirements that `IHashable` states. A
/// dictionary is not safe to use from more than one thread, and neither are a dictionary and a
/// copy of it, because the two can share their arrays.
[require(cpu_host_cpp)]
public struct Dictionary<K : IHashable, V>
{
    /// The keys that a dictionary had when the program read its `keys`, by the numbers that
    /// the entries had then. It is a value like a container: a program can keep it in a
    /// variable, pass it and return it, and no later operation on the dictionary changes it.
    public struct Keys
    {
        internal ArrayList<K> _list = ArrayList<K>();

        internal __init() {}

        /// The key of entry `index`. A key has no `set` or `ref` accessor, because the key of
        /// an entry never changes.
        ///
        /// Precondition: `index` is at least zero and less than the `count` that the
        /// dictionary had when the program read `keys`.
        public __subscript(int index) -> K
        {
            get
            {
                // The list checks the index as well. This check comes first, so that the
                // message names `keys`, which the program wrote, and not the list.
                _debugCheck(
                    index >= 0 && index < _list.count,
                    "`Dictionary.keys` was read at index %d, which is out of range for count %d",
                    index,
                    _list.count);
                return _list[index];
            }
        }
    }

    /// The values that a dictionary had when the program read its `values`, by the numbers
    /// that the entries had then. It is a value like a container: a program can keep it in a
    /// variable, pass it and return it, and no later operation on the dictionary changes it.
    public struct Values
    {
        internal ArrayList<V> _list = ArrayList<V>();

        internal __init() {}

        /// A copy of the value of entry `index`. A value has no `set` or `ref` accessor here:
        /// a program changes the value of an entry by assigning to the dictionary at the key.
        ///
        /// Precondition: `index` is at least zero and less than the `count` that the
        /// dictionary had when the program read `values`.
        public __subscript(int index) -> V
        {
            get
            {
                // As for `keys`, this check comes before the check of the list.
                _debugCheck(
                    index >= 0 && index < _list.count,
                    "`Dictionary.values` was read at index %d, which is out of range for count %d",
                    index,
                    _list.count);
                return _list[index];
            }
        }
    }

    /// The entries: element `i` of the three lists is the key, the value and the hash code of
    /// the key of entry `i`. The dictionary is copied on write because these lists are.
    private Keys _keys = Keys();
    private Values _values = Values();
    private ArrayList<HashCode> _hashes = ArrayList<HashCode>();

    /// The hash table, whose number of slots is zero or a power of two. A slot holds zero when
    /// it is free, and otherwise the number of an entry plus one. The slot of an entry is the
    /// first free one that `_insertSlot` found when it walked the slots from the home slot of
    /// the key, which is `hash & (slot count - 1)`, wrapping around at the end. At least a
    /// quarter of the slots are free, so every such walk ends.
    private ArrayList<int> _slots = ArrayList<int>();

    /// Create an empty dictionary.
    public __init() {}

    /// The number of entries.
    public property int count
    {
        get { return _hashes.count; }
    }

    /// Return whether the dictionary has an entry whose key is identical to `key`.
    public bool containsKey(K key) { return _findEntry(key, key.getHashCode()) >= 0; }

    /// The value of the entry whose key is identical to `key`, or `none` when the dictionary
    /// has no such entry.
    ///
    /// Writing a value replaces the value of that entry, or adds an entry of `key` and the
    /// value as the last entry when there is none. Writing `none` removes the entry, as
    /// `remove` does.
    public __subscript(K key) -> Optional<V>
    {
        get
        {
            let entry = _findEntry(key, key.getHashCode());
            if (entry < 0)
                return none;
            return _values._list[entry];
        }

        set
        {
            if (let value = newValue)
            {
                let hash = key.getHashCode();
                let entry = _findEntry(key, hash);
                if (entry >= 0)
                    _values._list[entry] = value;
                else
                    _appendEntry(key, value, hash);
            }
            else
            {
                remove(key);
            }
        }
    }

    /// Add an entry of `key` and `value` as the last entry and return `true`, when the
    /// dictionary has no entry whose key is identical to `key`. Return `false` and leave the
    /// dictionary alone when it has one.
    [mutating]
    public bool addIfNotExists(K key, V value)
    {
        let hash = key.getHashCode();
        if (_findEntry(key, hash) >= 0)
            return false;
        _appendEntry(key, value, hash);
        return true;
    }

    /// Remove the entry whose key is identical to `key` and return `true`. Return `false` and
    /// leave the dictionary alone when it has no such entry.
    [mutating]
    public bool remove(K key)
    {
        let hash = key.getHashCode();
        let entry = _findEntry(key, hash);
        if (entry < 0)
            return false;
        _freeSlot(hash, entry);
        _keys._list.removeAt(entry);
        _values._list.removeAt(entry);
        _hashes.removeAt(entry);

        // Every entry after the removed one now has a number that is one less, and its slot
        // still holds the old number. We visit these entries in the order of their numbers, so
        // the number that a walk looks for is higher than every number that is already
        // corrected, and the walk stops at the slot of its own entry.
        let mask = _slots.count - 1;
        let entryCount = _hashes.count;
        for (int moved = entry; moved < entryCount; moved++)
        {
            int slot = int(_hashes[moved] & HashCode(mask));
            while (_slots[slot] != moved + 2)
                slot = (slot + 1) & mask;
            _slots[slot] = moved + 1;
        }
        return true;
    }

    /// Remove all entries.
    [mutating]
    public void clear()
    {
        _keys._list.clear();
        _values._list.clear();
        _hashes.clear();
        _slots.clear();
    }

    /// The keys of the entries: `keys[i]` is the key of entry `i`. Reading the property takes
    /// constant time and copies no key: the result shares the keys with the dictionary, as a
    /// copy of a container shares its elements.
    public property Keys keys
    {
        get { return _keys; }
    }

    /// The values of the entries: `values[i]` is a copy of the value of entry `i`. Reading the
    /// property takes constant time and copies no value: the result shares the values with
    /// the dictionary, as a copy of a container shares its elements.
    public property Values values
    {
        get { return _values; }
    }

    /// Return the number of the entry of `key`, whose hash code is `hash`, or -1 when there is
    /// none.
    private int _findEntry(K key, HashCode hash)
    {
        let slotCount = _slots.count;
        if (slotCount == 0)
            return -1;
        let mask = slotCount - 1;
        int slot = int(hash & HashCode(mask));
        for (;;)
        {
            let entry = _slots[slot] - 1;
            if (entry < 0)
                return -1;
            if (_hashes[entry] == hash && _keys._list[entry].isIdenticalTo(key))
                return entry;
            slot = (slot + 1) & mask;
        }
    }

    /// Add an entry of `key`, whose hash code is `hash`, and `value` as the last entry. The
    /// caller makes sure that the dictionary has no entry of `key`.
    [mutating]
    private void _appendEntry(K key, V value, HashCode hash)
    {
        // The table doubles when the new entry would leave less than a quarter of the slots
        // free. The number of slots is zero or a multiple of four, so three quarters of it is
        // `slotCount - slotCount / 4`, which does not overflow as `slotCount * 3` would.
        let entryCount = _hashes.count;
        let slotCount = _slots.count;
        if (entryCount >= slotCount - slotCount / 4)
        {
            // Twice 2^30 slots is not a number that `int` holds.
            if (slotCount > (1 << 29))
                _fail("a `Dictionary` cannot hold more than %d entries", entryCount, 0);
            _rebuildSlots(slotCount == 0 ? 8 : slotCount * 2);
        }
        _insertSlot(hash, entryCount);
        _keys._list.append(key);
        _values._list.append(value);
        _hashes.append(hash);
    }

    /// Put entry `entry`, whose key has the hash code `hash`, into the first free slot at or
    /// after the home slot of the key.
    [mutating]
    private void _insertSlot(HashCode hash, int entry)
    {
        let mask = _slots.count - 1;
        int slot = int(hash & HashCode(mask));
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
            slots.append(0);
        _slots = slots;
        let entryCount = _hashes.count;
        for (int entry = 0; entry < entryCount; entry++)
            _insertSlot(_hashes[entry], entry);
    }

    /// Free the slot of entry `entry`, whose key has the hash code `hash`.
    [mutating]
    private void _freeSlot(HashCode hash, int entry)
    {
        let mask = _slots.count - 1;
        int free = int(hash & HashCode(mask));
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
            let home = int(_hashes[occupant - 1] & HashCode(mask));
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

/// Two dictionaries are identical when they have the same number of entries and the entries
/// with each number have identical keys and identical values. Two dictionaries that hold the
/// same entries in different orders are not identical.
[require(cpu_host_cpp)]
public extension<K : IHashable, V : IHashable> Dictionary<K, V> : IHashable
{
    public bool isIdenticalTo(Dictionary<K, V> other)
    {
        let entryCount = count;
        if (entryCount != other.count)
            return false;
        let otherKeys = other.keys;
        let otherValues = other.values;
        let thisKeys = keys;
        let thisValues = values;
        for (int i = 0; i < entryCount; i++)
        {
            if (!thisKeys[i].isIdenticalTo(otherKeys[i]))
                return false;
            if (!thisValues[i].isIdenticalTo(otherValues[i]))
                return false;
        }
        return true;
    }

    public HashCode getHashCode()
    {
        let entryCount = count;
        let thisKeys = keys;
        let thisValues = values;
        HashCode hash = HashCode(entryCount);
        for (int i = 0; i < entryCount; i++)
        {
            hash = combineHash(hash, thisKeys[i].getHashCode());
            hash = combineHash(hash, thisValues[i].getHashCode());
        }
        return hash;
    }
}
