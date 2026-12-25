// slang-rt-object.h
#ifndef SLANG_RT_OBJECT_H
#define SLANG_RT_OBJECT_H

// The object runtime of host code that does not go through the host C++ prelude, which today is
// the code of the LLVM back end. An instance of a Slang `class` is a reference-counted heap
// object that begins with a `SlangObjectHeader` (slang-host-object-runtime.h), followed by the
// fields of the class.
//
// The compiler lowers a class to a struct with that layout (`lowerClassTypes`), and counts the
// references of an instance with atomic instructions in the generated code itself. The
// generated code calls the functions below for what is not a few instructions: allocating and
// freeing an instance, destroying an instance whose last reference was released, and checking
// an instance after its `__deinit`. They are the C interface of the same definitions that the
// host C++ prelude uses, so an object behaves the same on both back ends.

#include "slang-host-object-runtime.h"
#include "slang-rt.h"

extern "C"
{
    /// Allocate an object of `size` bytes whose address is a multiple of `alignment`, which is a
    /// power of two. The size includes the object header. The object has a reference count of
    /// one, and every byte behind the header is zero. The function never returns null: it ends
    /// the program with an error when the memory cannot be allocated.
    SLANG_RT_API void* _slang_rt_alloc_object(size_t size, size_t alignment);

    /// Free `object`, whose counted references the caller has already released. The destroy
    /// function of a class calls it last.
    SLANG_RT_API void _slang_rt_free_object(void* object);

    /// Run `destroy`, the destroy function of the class of `object`, on `object`, whose last
    /// reference was released. The objects that `destroy` releases in turn are destroyed as
    /// well, without overflowing the stack however long the chain of objects is. The objects
    /// that `_slang_rt_end_deinit` destroys are the exception.
    SLANG_RT_API void _slang_rt_destroy_object(void* object, SlangDestroyObjectFunc destroy);

    /// End the program with an error if the `__deinit` of `object` left a reference to the
    /// object behind. `className` is the name of the class in the error message. The function
    /// first destroys the queued objects that still hold such a reference. `slang_endDeinit` in
    /// `prelude/slang-host-object-runtime.h` implements it.
    SLANG_RT_API void _slang_rt_end_deinit(void* object, const char* className);

    /// Return the number of objects that are allocated and not yet freed.
    SLANG_RT_API int64_t _slang_rt_get_live_object_count();
}

#endif
