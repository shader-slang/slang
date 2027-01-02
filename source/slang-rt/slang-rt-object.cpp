// slang-rt-object.cpp
//
// This file implements the object runtime that the code of the LLVM back end calls
// (`slang-rt-object.h`). It allocates and frees the memory of an object itself, and it takes
// the destruction of an object from the definitions that the host C++ prelude uses
// (`slang-host-object-runtime.h`), so that both back ends destroy objects the same way. The
// generated code counts references itself and calls none of these functions for that.
#include "slang-rt-object.h"

#include "slang-com-helper.h"

#include <new>
#include <stdlib.h>
#include <string.h>

// The compiler lowers a class to a struct that begins with a 64-bit reference count and a
// pointer (`createObjectHeaderType` in slang-ir-lower-class-types.cpp), and the code that it
// generates updates the count with atomic instructions on a 64-bit integer.
static_assert(sizeof(SlangObjectHeader) == 16, "the compiler assumes this size of the header");
static_assert(
    sizeof(std::atomic<int64_t>) == sizeof(int64_t),
    "the generated code updates the reference count as a 64-bit integer");

// The compiler lowers the header of an array object to a struct of the object header, a 64-bit
// element count and a pointer to the destroy function (`createArrayObjectHeaderType` in
// slang-ir-lower-class-types.cpp), and the generated code reads the two fields itself.
static_assert(
    sizeof(SlangRuntimeArrayObjectHeader) == 32,
    "the compiler assumes this size of the header of an array object");

// The compiler emits the table of the COM interfaces of a class as an array of structs of the
// four parts of a `SlangUUID` and an offset of the size of a pointer
// (`getComInterfaceEntryType` in slang-ir-lower-class-types.cpp).
static_assert(
    sizeof(SlangUUID) == 16 && offsetof(SlangRtComInterface, offset) == 16 &&
        sizeof(SlangRtComInterface) == 16 + sizeof(size_t),
    "the compiler assumes this layout of an entry of the table of COM interfaces");

// Returns `size` bytes whose address is a multiple of `alignment`, or null. `alignment` is a
// power of two.
static void* allocAlignedMemory(size_t size, size_t alignment)
{
#if defined(_WIN32)
    return _aligned_malloc(size, alignment);
#else
    // `posix_memalign` requires an alignment that is a multiple of the size of a pointer.
    if (alignment < sizeof(void*))
        alignment = sizeof(void*);
    void* memory = nullptr;
    if (posix_memalign(&memory, alignment, size) != 0)
        return nullptr;
    return memory;
#endif
}

// Frees memory that `allocAlignedMemory` returned.
static void freeAlignedMemory(void* memory)
{
#if defined(_WIN32)
    _aligned_free(memory);
#else
    free(memory);
#endif
}

// Returns `size` zero bytes for a new object, whose address is a multiple of `alignment`, and
// counts the object as alive.
static void* allocObjectMemory(size_t size, size_t alignment)
{
    void* memory = allocAlignedMemory(size, alignment);
    if (!memory)
    {
        slang_endProgramWithError(
            "an object of %llu bytes cannot be allocated",
            static_cast<unsigned long long>(size));
    }
    slang_getLiveObjectCounter().fetch_add(1, std::memory_order_relaxed);
    memset(memory, 0, size);
    return memory;
}

extern "C"
{
    SLANG_RT_API void* _slang_rt_alloc_object(size_t size, size_t alignment)
    {
        return new (allocObjectMemory(size, alignment)) SlangObjectHeader();
    }

    SLANG_RT_API void* _slang_rt_alloc_array_object(
        int64_t count,
        size_t elementsOffset,
        size_t elementSize,
        size_t alignment,
        SlangDestroyObjectFunc destroy)
    {
        // The generated code lays out the header by the layout rules of the program, and the
        // rules of `-fvk-use-scalar-layout` do not pad a struct to its alignment. With 32-bit
        // pointers the elements then begin at offset 28, in front of the end of the 32-byte
        // header that we construct below, so an object with few elements would be smaller than
        // that header. We allocate at least the size of the header.
        size_t size = slang_getRuntimeArrayObjectSize(count, elementsOffset, elementSize);
        if (size < sizeof(SlangRuntimeArrayObjectHeader))
            size = sizeof(SlangRuntimeArrayObjectHeader);
        auto object = new (allocObjectMemory(size, alignment)) SlangRuntimeArrayObjectHeader();
        object->elementCount = count;
        object->destroy = destroy;
        return object;
    }

    SLANG_RT_API void _slang_rt_free_object(void* object)
    {
        slang_getLiveObjectCounter().fetch_sub(1, std::memory_order_relaxed);
        static_cast<SlangObjectHeader*>(object)->~SlangObjectHeader();
        freeAlignedMemory(object);
    }

    SLANG_RT_API void _slang_rt_destroy_object(void* object, SlangDestroyObjectFunc destroy)
    {
        slang_destroyObject(static_cast<SlangObjectHeader*>(object), destroy);
    }

    SLANG_RT_API void _slang_rt_end_deinit(void* object, const char* className)
    {
        slang_endDeinit(static_cast<SlangObjectHeader*>(object), className);
    }

    SLANG_RT_API int64_t _slang_rt_get_live_object_count()
    {
        return slang_getLiveObjectCount();
    }

    SLANG_RT_API SlangResult _slang_rt_query_com_interface(
        void* object,
        const SlangRtComInterface* interfaces,
        size_t count,
        const SlangUUID* uuid,
        void** outInterface)
    {
        for (size_t i = 0; i < count; i++)
        {
            if (interfaces[i].guid != *uuid)
                continue;
            slang_retainObject(static_cast<SlangObjectHeader*>(object));
            *outInterface = static_cast<char*>(object) + interfaces[i].offset;
            return SLANG_OK;
        }
        return SLANG_E_NO_INTERFACE;
    }

    SLANG_RT_API void _slang_rt_end_program_with_error(
        const char* format,
        int32_t first,
        int32_t second)
    {
        slang_endProgramWithError(format, first, second);
    }
}
