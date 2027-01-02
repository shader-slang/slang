// slang-rt-object.h
#ifndef SLANG_RT_OBJECT_H
#define SLANG_RT_OBJECT_H

// The object runtime of host code that does not go through the host C++ prelude, which today is
// the code of the LLVM back end. An instance of a Slang `class` is a reference-counted heap
// object that begins with a `SlangObjectHeader` (slang-host-object-runtime.h), followed by the
// fields of the class. An array object (`RuntimeArrayObject<T>`) begins with a
// `SlangRuntimeArrayObjectHeader`, followed by its elements.
//
// The compiler lowers a class and an array object to structs with those layouts
// (`lowerClassTypes`), and counts the references of an object with atomic instructions in the
// generated code itself. The generated code calls the functions below for what is not a few
// instructions: allocating and freeing an object, destroying an object whose last reference
// was released, and checking an instance after its `__deinit`. They are the C interface of the
// same definitions that the host C++ prelude uses, so an object behaves the same on both back
// ends.

#include "slang-host-object-runtime.h"
#include "slang-rt.h"

extern "C"
{
    /// Allocate an object of `size` bytes whose address is a multiple of `alignment`, which is a
    /// power of two. The size includes the object header. The object has a reference count of
    /// one, and every byte behind the header is zero. The function never returns null: it ends
    /// the program with an error when the memory cannot be allocated.
    SLANG_RT_API void* _slang_rt_alloc_object(size_t size, size_t alignment);

    /// Allocate an array object with `count` elements of `elementSize` bytes each, which begins
    /// with a `SlangRuntimeArrayObjectHeader` and has its first element `elementsOffset` bytes
    /// behind its start. The address of the object is a multiple of `alignment`, which is a
    /// power of two. The object has a reference count of one, remembers `count` and `destroy`,
    /// and every element is zero. A count that is negative or too large for an object ends the
    /// program with an error.
    SLANG_RT_API void* _slang_rt_alloc_array_object(
        int64_t count,
        size_t elementsOffset,
        size_t elementSize,
        size_t alignment,
        SlangDestroyObjectFunc destroy);

    /// Free `object`, whose counted references the caller has already released. The destroy
    /// function of a class or of an array object calls it last.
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

    /// A COM interface that an instance of a class implements: the reference to the interface
    /// with the identifier `guid` is the address `offset` bytes into the instance, where the
    /// instance holds the pointer to its virtual table for the interface.
    struct SlangRtComInterface
    {
        SlangUUID guid;
        size_t offset;
    };

    /// The `queryInterface` of `object`, an instance of a class that implements the `count`
    /// COM interfaces at `interfaces`. When `uuid` names one of them, the function stores the
    /// reference to that interface at `outInterface`, adds a reference to the object for it
    /// and returns `SLANG_OK`. Otherwise it returns `SLANG_E_NO_INTERFACE`.
    SLANG_RT_API SlangResult _slang_rt_query_com_interface(
        void* object,
        const SlangRtComInterface* interfaces,
        size_t count,
        const SlangUUID* uuid,
        void** outInterface);

    /// End the program with exit code 1 after printing an error message, which `format`,
    /// `first` and `second` give like the arguments of `printf`. The function does not return.
    /// It is the C interface of `slang_endProgramWithError` for a message with up to two
    /// numbers, which is what the `collections` module reports.
    SLANG_RT_API void _slang_rt_end_program_with_error(
        const char* format,
        int32_t first,
        int32_t second);
}

#endif
