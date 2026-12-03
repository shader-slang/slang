#ifndef SLANG_CPP_HOST_PRELUDE_H
#define SLANG_CPP_HOST_PRELUDE_H

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>

#define SLANG_COM_PTR_ENABLE_REF_OPERATOR 1

#include "../source/slang-rt/slang-rt.h"
#include "slang-com-ptr.h"
#include "slang-cpp-types.h"

#ifdef SLANG_LLVM
#include "slang-llvm.h"
#else // SLANG_LLVM
#if SLANG_GCC_FAMILY && __GNUC__ < 6
#include <cmath>
#define SLANG_PRELUDE_STD std::
#else
#include <math.h>
#define SLANG_PRELUDE_STD
#endif

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#endif // SLANG_LLVM

// Is intptr_t not equal to equal-width sized integer type?
#if defined(__APPLE__)
#define SLANG_INTPTR_TYPE_IS_DISTINCT 1
#else
#define SLANG_INTPTR_TYPE_IS_DISTINCT 0
#endif

#if defined(_MSC_VER)
#define SLANG_PRELUDE_SHARED_LIB_EXPORT __declspec(dllexport)
#else
#define SLANG_PRELUDE_SHARED_LIB_EXPORT __attribute__((__visibility__("default")))
// #   define SLANG_PRELUDE_SHARED_LIB_EXPORT __attribute__ ((dllexport))
// __attribute__((__visibility__("default")))
#endif

#ifdef __cplusplus
#define SLANG_PRELUDE_EXTERN_C extern "C"
#define SLANG_PRELUDE_EXTERN_C_START \
    extern "C"                       \
    {
#define SLANG_PRELUDE_EXTERN_C_END }
#else
#define SLANG_PRELUDE_EXTERN_C
#define SLANG_PRELUDE_EXTERN_C_START
#define SLANG_PRELUDE_EXTERN_C_END
#endif

#include "slang-cpp-scalar-intrinsics.h"

using namespace Slang;

template<typename TResult, typename... Args>
using Slang_FuncType = TResult(SLANG_MCALL*)(Args...);

// Slang `class` instances are reference counted explicitly: the compiler inserts `retain` and
// `release` operations (see `insertExplicitOwnership`), so generated code holds class references
// as raw pointers and calls the functions below.
//
// Every class instance begins with a `SlangObjectHeader`: the reference count, followed by a
// pointer that is reserved for run-time type information. We use this one layout for every back
// end that supports classes, so that the count and the type of an object sit at the same offsets
// whichever back end produced the code that uses it. A positive count is a local-mode count
// that only the owning thread changes, through a relaxed load and a relaxed store; zero and
// negative counts are reserved for a future shared mode.
//
// Generated C++ does not need run-time type information yet. A class has no subclasses, so the
// class of a reference is known wherever the reference is released, and each release names the
// destroy function that the compiler generated for that class.
struct SlangObjectHeader
{
    SlangObjectHeader()
        : rc(1), rtti(nullptr)
    {
    }
    SlangObjectHeader(const SlangObjectHeader&) = delete;
    SlangObjectHeader& operator=(const SlangObjectHeader&) = delete;

    std::atomic<int64_t> rc;
    void* rtti;
};

static_assert(offsetof(SlangObjectHeader, rc) == 0, "an object begins with its reference count");
static_assert(
    offsetof(SlangObjectHeader, rtti) == sizeof(int64_t),
    "the type information pointer follows the reference count");

typedef void (*SlangDestroyObjectFunc)(SlangObjectHeader* object);

// Counts the class instances that are allocated and not yet freed, so that tests can check that
// a program releases every object it creates.
inline std::atomic<int64_t>& slang_getLiveObjectCounter()
{
    static std::atomic<int64_t> counter{0};
    return counter;
}

inline int64_t slang_getLiveObjectCount()
{
    return slang_getLiveObjectCounter().load(std::memory_order_relaxed);
}

// Allocates a zero-initialized instance of class `T` with a count of one.
template<typename T>
inline T* slang_allocObject()
{
    slang_getLiveObjectCounter().fetch_add(1, std::memory_order_relaxed);
    return new T();
}

// Frees an instance whose fields the compiler-generated destroy function has already released.
template<typename T>
inline void slang_freeObject(T* object)
{
    slang_getLiveObjectCounter().fetch_sub(1, std::memory_order_relaxed);
    delete object;
}

// Adapts `destroy`, the destroy function of class `T`, to a function that takes the object
// header, so that `slang_destroyObject` can run the destroy function of any class.
template<typename T, void (*destroy)(T*)>
inline void slang_destroyObjectThunk(SlangObjectHeader* object)
{
    destroy(static_cast<T*>(object));
}

// Runs `destroy` on an object whose last reference was released.
//
// Destroying an object releases its fields, which can destroy further objects, as in a long
// linked list. We bound the nesting depth and queue deeper objects on a list that the outermost
// destruction drains, so such a release does not overflow the stack. A queued object no longer
// needs its header, so the list keeps the link to the next object in the count and the destroy
// function in the type information pointer.
inline void slang_destroyObject(SlangObjectHeader* object, SlangDestroyObjectFunc destroy)
{
    static thread_local int depth = 0;
    static thread_local SlangObjectHeader* pending = nullptr;
    const int kMaxDestroyDepth = 64;
    if (depth >= kMaxDestroyDepth)
    {
        object->rc.store(int64_t(intptr_t(pending)), std::memory_order_relaxed);
        object->rtti = reinterpret_cast<void*>(destroy);
        pending = object;
        return;
    }
    depth++;
    destroy(object);
    if (depth == 1)
    {
        while (pending)
        {
            SlangObjectHeader* next = pending;
            pending = (SlangObjectHeader*)intptr_t(next->rc.load(std::memory_order_relaxed));
            reinterpret_cast<SlangDestroyObjectFunc>(next->rtti)(next);
        }
    }
    depth--;
}

// Adds one reference to `object` and returns the new count. A null reference is ignored.
inline int64_t slang_retainObject(SlangObjectHeader* object)
{
    if (!object)
        return 0;
    int64_t count = object->rc.load(std::memory_order_relaxed) + 1;
    object->rc.store(count, std::memory_order_relaxed);
    return count;
}

// Drops one reference to `object`, an instance of class `T`, and returns the new count. When
// that was the last reference, the object is destroyed with `destroy`, the destroy function
// that the compiler generated for `T`. A null reference is ignored.
template<typename T, void (*destroy)(T*)>
inline int64_t slang_releaseObject(T* object)
{
    if (!object)
        return 0;
    SlangObjectHeader* header = object;
    int64_t count = header->rc.load(std::memory_order_relaxed) - 1;
    header->rc.store(count, std::memory_order_relaxed);
    if (count == 0)
        slang_destroyObject(header, &slang_destroyObjectThunk<T, destroy>);
    return count;
}

// A class that implements COM interfaces keeps them in a `ComInterfaces` member named
// `comInterfaces`, which follows the object header:
//
//     struct MyClass : SlangObjectHeader
//     {
//         struct ComInterfaces : public IFoo { ... };
//         ComInterfaces comInterfaces;
//         ...fields...
//     };
//
// The object therefore begins with its header, as every class instance does, while a COM
// reference to it points at `comInterfaces`, which begins with the virtual table pointer that
// COM requires. The two kinds of reference differ by the offset of the member, and they share
// the count in the header, so the last release of either kind destroys the whole object.

// Returns the object whose member `member` is located at `memberAddress`.
template<typename TObject, typename TMember>
inline TObject* slang_getContainingObject(TMember* memberAddress, TMember TObject::*member)
{
    // A member sits at the same offset in every object of its class, so we measure the offset
    // from a pointer that is never dereferenced.
    TObject* base = reinterpret_cast<TObject*>(memberAddress);
    ptrdiff_t offset = reinterpret_cast<char*>(&(base->*member)) - reinterpret_cast<char*>(base);
    return reinterpret_cast<TObject*>(reinterpret_cast<char*>(memberAddress) - offset);
}

// Returns the COM interfaces of `object`, which a COM reference to the object points at. A null
// reference yields null.
template<typename T>
inline typename T::ComInterfaces* slang_getComInterfaces(T* object)
{
    return object ? &object->comInterfaces : nullptr;
}

// Returns the instance of class `T` that the COM reference `comInterface` refers to. A null
// reference yields null.
template<typename T, typename TInterface>
inline T* slang_getObjectOfComInterface(TInterface* comInterface)
{
    if (!comInterface)
        return nullptr;
    return static_cast<typename T::ComInterfaces*>(comInterface)->getObject();
}

// Implements `getObject` and `ISlangUnknown` for the `ComInterfaces` member of `CLASS`.
// `getObject` returns the object that the interfaces belong to, and the `ISlangUnknown` methods
// operate on the count in the header of that object. `DESTROY` is the destroy function that the
// compiler generated for the class, and `ComInterfaces` provides `getInterface`.
#define SLANG_OBJECT_COM_INTERFACES(CLASS, DESTROY)                                                \
    CLASS* getObject()                                                                             \
    {                                                                                              \
        return slang_getContainingObject(this, &CLASS::comInterfaces);                             \
    }                                                                                              \
    SLANG_NO_THROW SlangResult SLANG_MCALL queryInterface(SlangUUID const& uuid, void** outObject) \
        SLANG_OVERRIDE                                                                             \
    {                                                                                              \
        void* intf = getInterface(uuid);                                                           \
        if (!intf)                                                                                 \
            return SLANG_E_NO_INTERFACE;                                                           \
        slang_retainObject(getObject());                                                           \
        *outObject = intf;                                                                         \
        return SLANG_OK;                                                                           \
    }                                                                                              \
    SLANG_NO_THROW uint32_t SLANG_MCALL addRef() SLANG_OVERRIDE                                    \
    {                                                                                              \
        return uint32_t(slang_retainObject(getObject()));                                          \
    }                                                                                              \
    SLANG_NO_THROW uint32_t SLANG_MCALL release() SLANG_OVERRIDE                                   \
    {                                                                                              \
        return uint32_t(slang_releaseObject<CLASS, &DESTROY>(getObject()));                        \
    }

#endif
