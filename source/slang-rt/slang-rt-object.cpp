// slang-rt-object.cpp
//
// This file implements the object runtime that the code of the LLVM back end calls
// (`slang-rt-object.h`). It allocates and frees the memory of an object itself, and it takes
// the destruction of an object from the definitions that the host C++ prelude uses
// (`slang-host-object-runtime.h`), so that both back ends destroy objects the same way. The
// generated code counts references itself and calls none of these functions for that.
#include "slang-rt-object.h"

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

extern "C"
{
    SLANG_RT_API void* _slang_rt_alloc_object(size_t size, size_t alignment)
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
        return new (memory) SlangObjectHeader();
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
}
