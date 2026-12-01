#pragma once

#include "core/slang-dictionary.h"
#include "core/slang-exception.h"
#include "core/slang-list.h"
#include "core/slang-memory-arena.h"
#include "slang-hgvm-types.h"

#include <new>
#include <utility>

namespace Slang::HGVM
{

/// Allocates `size` bytes aligned to `alignment` with the allocator selected by the core library,
/// so mimalloc-enabled builds do not cross allocator boundaries. Returns null on failure.
void* allocateAlignedStorage(size_t size, size_t alignment);

/// Frees storage returned by `allocateAlignedStorage`.
void deallocateAlignedStorage(void* storage);

/// Owns the memory and the type descriptors of one VM's heap objects.
///
/// Every heap object is allocated by `createObject` and freed by `freeObject`, which also count
/// live objects and report allocation events, so no object type does its own bookkeeping.
///
/// Consider a program that builds a linked list of a million `Node` objects and then drops its
/// head. Releasing the head destroys the first node, which releases the second, and so on. If each
/// destruction ran inside the previous one, the chain would exhaust the C++ stack. The heap
/// therefore lets destructions nest only `kMaxDestroyDepth` levels deep; it queues any deeper
/// object and destroys it after the outermost destruction returns.
///
/// Every object of a VM points at a descriptor owned here, so the heap must outlive all of the
/// VM's objects. The live-object count lets the VM report objects that outlive their programs.
class ManagedHeap
{
public:
    ManagedHeap();
    ManagedHeap(const ManagedHeap&) = delete;
    ManagedHeap& operator=(const ManagedHeap&) = delete;

    /// Sets the C++ destroy function shared by every host object of `kind`, such as a texture.
    void registerHostType(HeapObjectKind kind, DestroyObjectFunc destroy);

    /// Returns the descriptor shared by every host object of `kind`.
    const TypeDescriptor* getHostDescriptor(HeapObjectKind kind) const;

    /// Creates an unpublished descriptor of a class, box payload, or runtime-array type.
    ///
    /// The descriptor lives until the heap is destroyed. A staging transaction publishes it with
    /// `publishProgramDescriptor` when it commits; a failed transaction leaves it unpublished, so
    /// no later lookup finds it.
    TypeDescriptor* createProgramDescriptor(HeapObjectKind kind, Address typeAddress);

    /// Copies `offsets` into descriptor storage owned by this heap.
    ManagedFieldOffsets copyManagedFieldOffsets(ConstArrayView<uint32_t> offsets);

    /// Returns the published descriptor of a class, box payload, or runtime-array type, or null.
    ///
    /// For example, a second program that allocates the class `Holder` finds the descriptor that
    /// the first program's staging published under `Holder`'s canonical type address, so objects
    /// from both programs share one dynamic type.
    TypeDescriptor* findProgramDescriptor(HeapObjectKind kind, Address typeAddress) const;

    /// Publishes a descriptor created by a staging transaction once that transaction commits.
    void publishProgramDescriptor(TypeDescriptor* descriptor);

    /// Returns the key that identifies a program descriptor by its kind and canonical type.
    static uint64_t getProgramDescriptorKey(HeapObjectKind kind, Address typeAddress);

    /// Allocates `byteSize` bytes aligned to `byteAlignment` and constructs a `T` at their start.
    ///
    /// `T` derives from `ObjectHeader`, takes the descriptor as its first constructor argument,
    /// and may be followed in the same allocation by bytes it does not declare, as the fields of
    /// a class instance follow its header. The new object holds one reference.
    template<typename T, typename... TArgs>
    T* createSizedObject(
        const TypeDescriptor* type,
        size_t byteSize,
        size_t byteAlignment,
        TArgs&&... args)
    {
        static_assert(std::is_base_of_v<ObjectHeader, T>);
        SLANG_ASSERT(type && type->heap == this);
        SLANG_ASSERT(byteSize >= sizeof(T) && byteAlignment >= alignof(T));
        void* storage = allocateAlignedStorage(byteSize, byteAlignment);
        if (!storage)
            throw Exception("HGVM could not allocate a heap object");
        T* object = nullptr;
        try
        {
            object = ::new (storage) T(type, std::forward<TArgs>(args)...);
        }
        catch (...)
        {
            deallocateAlignedStorage(storage);
            throw;
        }
        noteAllocated(object, byteSize);
        return object;
    }

    /// Allocates and constructs a `T` that occupies exactly `sizeof(T)` bytes.
    template<typename T, typename... TArgs>
    T* createObject(const TypeDescriptor* type, TArgs&&... args)
    {
        return createSizedObject<T>(type, sizeof(T), alignof(T), std::forward<TArgs>(args)...);
    }

    /// Destroys a `T` created by this heap and frees its allocation.
    ///
    /// The allocation starts at the `T` object, which differs from its `ObjectHeader` subobject
    /// when `T` has a polymorphic base listed before the header.
    template<typename T>
    void freeObject(T* object) noexcept
    {
        const ObjectHeader* header = object;
        const TypeDescriptor* type = object->type;
        void* storage = object;
        object->~T();
        deallocateAlignedStorage(storage);
        noteFreed(header, type);
    }

    /// Allocates storage owned by an object, such as the elements of a runtime array.
    void* allocatePayload(size_t byteSize, size_t byteAlignment);

    /// Frees storage returned by `allocatePayload`.
    void freePayload(void* payload) noexcept;

    /// Returns the number of objects that have been allocated and not yet freed.
    int64_t getLiveObjectCount() const { return m_liveObjectCount; }

    /// Runs `object`'s destroy function, or queues it when destructions are already nested
    /// `kMaxDestroyDepth` levels deep.
    void destroy(ObjectHeader* object) noexcept;

    static constexpr uint32_t kMaxDestroyDepth = 128;

#if SLANG_ENABLE_HGVM_EVENT_TRACKING
    RefPtr<EventTracker> eventTracker;
#endif

private:
    void noteAllocated(const ObjectHeader* object, uint64_t byteSize) noexcept;
    void noteFreed(const ObjectHeader* object, const TypeDescriptor* type) noexcept;

    TypeDescriptor m_hostDescriptors[kHeapObjectKindCount];
    /// Holds program descriptors and their field-offset tables until the heap is destroyed.
    MemoryArena m_descriptorStorage;
    Dictionary<uint64_t, TypeDescriptor*> m_programDescriptors;
    int64_t m_liveObjectCount = 0;
    uint32_t m_destroyDepth = 0;
    List<ObjectHeader*> m_deferredDestroys;
};

} // namespace Slang::HGVM
