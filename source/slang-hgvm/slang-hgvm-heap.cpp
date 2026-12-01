#include "slang-hgvm-heap.h"

#include "core/slang-allocator.h"

#include <cstdlib>

namespace Slang::HGVM
{

void* allocateAlignedStorage(size_t size, size_t alignment)
{
#if defined(SLANG_ENABLE_MIMALLOC)
    void* result = mi_malloc_aligned(size, alignment);
#elif SLANG_WINDOWS_FAMILY
    void* result = _aligned_malloc(size, alignment);
#elif defined(__CYGWIN__)
    void* result = aligned_alloc(alignment, size);
#else
    void* result = nullptr;
    if (posix_memalign(&result, alignment, size) != 0)
        return nullptr;
#endif
    return result;
}

void deallocateAlignedStorage(void* storage)
{
#if defined(SLANG_ENABLE_MIMALLOC)
    mi_free(storage);
#elif SLANG_WINDOWS_FAMILY
    _aligned_free(storage);
#else
    free(storage);
#endif
}

ManagedHeap::ManagedHeap()
    : m_descriptorStorage(4096)
{
    for (uint32_t i = 0; i < kHeapObjectKindCount; ++i)
    {
        m_hostDescriptors[i].kind = HeapObjectKind(i);
        m_hostDescriptors[i].heap = this;
    }
}

void ManagedHeap::registerHostType(HeapObjectKind kind, DestroyObjectFunc destroy)
{
    SLANG_RELEASE_ASSERT(uint32_t(kind) < kHeapObjectKindCount);
    m_hostDescriptors[uint32_t(kind)].destroy = destroy;
}

const TypeDescriptor* ManagedHeap::getHostDescriptor(HeapObjectKind kind) const
{
    SLANG_ASSERT(uint32_t(kind) < kHeapObjectKindCount);
    const TypeDescriptor* descriptor = &m_hostDescriptors[uint32_t(kind)];
    SLANG_ASSERT(descriptor->destroy && "HGVM host object kind has no registered destroy function");
    return descriptor;
}

uint64_t ManagedHeap::getProgramDescriptorKey(HeapObjectKind kind, Address typeAddress)
{
    // Staged type addresses keep their payload in the low 32 bits and their tag in the high byte,
    // so bits 48 to 55 are free to hold the kind.
    SLANG_ASSERT((typeAddress.getUnsignedPayload() >> 48) == 0);
    return typeAddress.value | (uint64_t(kind) << 48);
}

TypeDescriptor* ManagedHeap::createProgramDescriptor(HeapObjectKind kind, Address typeAddress)
{
    SLANG_ASSERT(
        kind == HeapObjectKind::Class || kind == HeapObjectKind::Box ||
        kind == HeapObjectKind::RuntimeArray);
    auto descriptor = ::new (m_descriptorStorage.allocate<TypeDescriptor>()) TypeDescriptor();
    descriptor->kind = kind;
    descriptor->heap = this;
    descriptor->typeAddress = typeAddress;
    return descriptor;
}

ManagedFieldOffsets ManagedHeap::copyManagedFieldOffsets(ConstArrayView<uint32_t> offsets)
{
    ManagedFieldOffsets result = {nullptr, uint32_t(offsets.getCount())};
    if (offsets.getCount())
        result.offsets =
            m_descriptorStorage.allocateAndCopyArray(offsets.getBuffer(), offsets.getCount());
    return result;
}

TypeDescriptor* ManagedHeap::findProgramDescriptor(HeapObjectKind kind, Address typeAddress) const
{
    TypeDescriptor* descriptor = nullptr;
    m_programDescriptors.tryGetValue(getProgramDescriptorKey(kind, typeAddress), descriptor);
    return descriptor;
}

void ManagedHeap::publishProgramDescriptor(TypeDescriptor* descriptor)
{
    SLANG_ASSERT(descriptor && descriptor->heap == this && descriptor->destroy);
    bool added = m_programDescriptors.addIfNotExists(
        getProgramDescriptorKey(descriptor->kind, descriptor->typeAddress),
        descriptor);
    SLANG_RELEASE_ASSERT(added && "HGVM published one type descriptor twice");
}

void* ManagedHeap::allocatePayload(size_t byteSize, size_t byteAlignment)
{
    void* payload = allocateAlignedStorage(byteSize, byteAlignment);
    if (!payload)
        throw Exception("HGVM could not allocate an object payload");
#if SLANG_ENABLE_HGVM_EVENT_TRACKING
    SLANG_HGVM_TRACK(
        eventTracker.get(),
        trackPayloadAlloc(payload, byteSize, uint32_t(byteAlignment)));
#endif
    return payload;
}

void ManagedHeap::freePayload(void* payload) noexcept
{
    if (!payload)
        return;
#if SLANG_ENABLE_HGVM_EVENT_TRACKING
    SLANG_HGVM_TRACK(eventTracker.get(), trackPayloadFree(payload));
#endif
    deallocateAlignedStorage(payload);
}

void ManagedHeap::noteAllocated(const ObjectHeader* object, uint64_t byteSize) noexcept
{
    SLANG_ASSERT(object->type && object->type->heap == this);
    ++m_liveObjectCount;
#if SLANG_ENABLE_HGVM_EVENT_TRACKING
    SLANG_HGVM_TRACK(eventTracker.get(), trackHeapAlloc(object, object->type->kind, byteSize));
#else
    SLANG_UNUSED(byteSize);
#endif
}

void ManagedHeap::noteFreed(const ObjectHeader* object, const TypeDescriptor* type) noexcept
{
    SLANG_ASSERT(m_liveObjectCount > 0);
    --m_liveObjectCount;
#if SLANG_ENABLE_HGVM_EVENT_TRACKING
    SLANG_HGVM_TRACK(eventTracker.get(), trackHeapFree(object, type->kind));
#else
    SLANG_UNUSED(object);
    SLANG_UNUSED(type);
#endif
}

void ManagedHeap::destroy(ObjectHeader* object) noexcept
{
    if (m_destroyDepth >= kMaxDestroyDepth)
    {
        m_deferredDestroys.add(object);
        return;
    }
    ++m_destroyDepth;
    object->type->destroy(object);
    if (m_destroyDepth == 1)
    {
        // The outermost destruction drains the queue. Each queued destruction starts at depth one,
        // so it may nest and queue again, but never deeper than the limit.
        while (m_deferredDestroys.getCount())
        {
            ObjectHeader* next = m_deferredDestroys.getLast();
            m_deferredDestroys.removeLast();
            next->type->destroy(next);
        }
    }
    --m_destroyDepth;
}

void destroyObject(ObjectHeader* object) noexcept
{
    object->type->heap->destroy(object);
}

} // namespace Slang::HGVM
