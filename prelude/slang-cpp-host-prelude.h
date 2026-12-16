#ifndef SLANG_CPP_HOST_PRELUDE_H
#define SLANG_CPP_HOST_PRELUDE_H

#include "../source/slang-rt/slang-rt.h"
#include "slang-com-helper.h"
#include "slang-cpp-types.h"

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#include <utility>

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
// An instance of an ordinary Slang class, which is every class that the compiler supports
// today, begins with a `SlangObjectHeader`: the reference count, followed by a pointer that is
// reserved for run-time type information. We use this layout on every back end that supports
// such classes, so that the count and the type of an object sit at the same offsets whichever
// back end produced the code that uses it. The layout belongs to this prelude and not to the
// IR: `retain`, `release` and `freeObject` do not say where the count of an object is, so a
// class that has to follow the object model of another ecosystem can be given a layout of its
// own.
//
// The count is atomic, so that the references to one object can be retained and released on
// different threads, as the COM references that a program hands to its host can be.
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

// Counts the class instances and array objects that are allocated and not yet freed, so that
// tests can check that a program releases every object it creates.
inline std::atomic<int64_t>& slang_getLiveObjectCounter()
{
    static std::atomic<int64_t> counter{0};
    return counter;
}

inline int64_t slang_getLiveObjectCount()
{
    return slang_getLiveObjectCounter().load(std::memory_order_relaxed);
}

// Allocates an instance of class `T` with a count of one and with every field zero, which is
// what `allocObj` promises: the fields of a new object hold no references.
template<typename T>
inline T* slang_allocObject()
{
    slang_getLiveObjectCounter().fetch_add(1, std::memory_order_relaxed);
    // The fields are zero because `new T()` value-initializes the object. A generated class
    // declares no constructor, so C++ first sets the whole object to zero and then runs the
    // implicit constructor. `new T`, without the parentheses, would leave out the first step
    // and give the fields arbitrary contents.
    //
    // We allocate with `new` rather than `calloc` because parts of an object are C++ objects
    // that the implicit constructor has to set up: the header, whose constructor sets the count
    // to one; the virtual table pointers of `comInterfaces`; and the fields of type `String`.
    return new T();
}

// Frees an instance whose counted references the compiler-generated destroy function has
// already released.
template<typename T>
inline void slang_freeObject(T* object)
{
    slang_getLiveObjectCounter().fetch_sub(1, std::memory_order_relaxed);
    // `delete` runs the destructor of `T`, which releases what the IR does not count: the
    // strings that fields of type `String` hold.
    delete object;
}

// Adapts `destroy`, the destroy function of class `T`, to a function that takes the object
// header, so that `slang_destroyObject` can run the destroy function of any class.
template<typename T, void (*destroy)(T*)>
inline void slang_destroyObjectThunk(SlangObjectHeader* object)
{
    destroy(static_cast<T*>(object));
}

// What `slang_destroyObject` keeps track of on each thread: how deeply its calls are nested,
// and the objects whose destruction it has put off, the one queued last first.
struct SlangDestroyState
{
    int depth = 0;
    SlangObjectHeader* pending = nullptr;
};

inline SlangDestroyState& slang_getDestroyState()
{
    static thread_local SlangDestroyState state;
    return state;
}

// Destroys the object that was queued last.
inline void slang_destroyQueuedObject(SlangDestroyState& state)
{
    SlangObjectHeader* object = state.pending;
    state.pending = (SlangObjectHeader*)intptr_t(object->rc.load(std::memory_order_relaxed));
    reinterpret_cast<SlangDestroyObjectFunc>(object->rtti)(object);
}

// Runs `destroy` on an object whose last reference was released. The objects that this
// releases in turn, such as the rest of a long linked list, are destroyed as well, without
// overflowing the stack however long the chain is.
inline void slang_destroyObject(SlangObjectHeader* object, SlangDestroyObjectFunc destroy)
{
    // The destroy function of an object releases the fields of the object, and a release that
    // drops the last reference to another object calls this function again. A list of a million
    // nodes would therefore nest a million calls, so we bound the nesting depth: an object that
    // is reached at the bound is queued, and the outermost call destroys the queued objects
    // once its own object is destroyed.
    SlangDestroyState& state = slang_getDestroyState();
    const int kMaxDestroyDepth = 32;
    if (state.depth >= kMaxDestroyDepth)
    {
        // Nothing refers to a queued object any more, and its destroy function has not started,
        // so nothing reads its header. We use the header as the list node: the count holds the
        // link to the next queued object, and the type information pointer holds the destroy
        // function to run on this one.
        object->rc.store(int64_t(intptr_t(state.pending)), std::memory_order_relaxed);
        object->rtti = reinterpret_cast<void*>(destroy);
        state.pending = object;
        return;
    }

    state.depth++;
    destroy(object);

    // The outermost call drains the queue, because the stack is at its shallowest there.
    // Destroying a queued object can queue further objects, which the same loop then destroys,
    // so the loop ends when no object is left.
    if (state.depth == 1)
    {
        while (state.pending)
            slang_destroyQueuedObject(state);
    }
    state.depth--;
}

// Ends the program with exit code 1 after printing an error message, which is given like the
// arguments of `printf`. Generated code calls it when the program cannot continue.
[[noreturn]] inline void slang_endProgramWithError(const char* format, ...)
{
    // We end the process with `_Exit` rather than `abort` so that every platform reports the
    // same exit code and none opens a dialog. `_Exit` does not write out buffered output, so we
    // flush what the program has printed so far, and then the error.
    fflush(nullptr);
    fputs("error: ", stderr);
    va_list arguments;
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
    fputc('\n', stderr);
    fflush(stderr);
    _Exit(1);
}

// Prepares `object`, whose last reference was released, for the `__deinit` of its class. The
// destroy function of a class that declares `__deinit` calls this function, then the
// deinitializer, then `slang_endDeinit`.
inline void slang_beginDeinit(SlangObjectHeader* object)
{
    // The deinitializer is a method of the object, so its code may retain and release `this`,
    // for example when it passes `this` to a function that keeps it in a local variable. The
    // destroy function holds one reference while the deinitializer runs, so that such a
    // release does not bring the count to zero and destroy the object a second time. We store
    // the count rather than add to it because `slang_destroyObject` uses the count of a queued
    // object as a link.
    object->rc.store(1, std::memory_order_relaxed);
}

// Checks that the `__deinit` of `object` left no reference to the object behind, and ends the
// program with an error if it did.
inline void slang_endDeinit(SlangObjectHeader* object, const char* className)
{
    // A deinitializer that stored `this`, say in a global variable or in a field of another
    // object, leaves a reference to an object that is about to be freed. The count tells:
    // only the reference that `slang_beginDeinit` set up may be left. A thread that the
    // deinitializer handed `this` to has to be done with it before the deinitializer returns,
    // which is also what makes its updates of the count visible here.
    //
    // A reference can also be left in an object that the deinitializer released but that is
    // not destroyed yet. Consider a deinitializer that wraps `this` in a `Box` for a call and
    // drops the box afterwards. When the nesting of `slang_destroyObject` is at its bound, the
    // box is queued and still holds its reference here. The objects that this deinitializer
    // queued are the ones queued last, so we destroy queued objects until the count is back
    // to one.
    SlangDestroyState& state = slang_getDestroyState();
    while (object->rc.load(std::memory_order_relaxed) != 1 && state.pending)
        slang_destroyQueuedObject(state);
    if (object->rc.load(std::memory_order_relaxed) == 1)
        return;

    // The program cannot continue: the object must not be freed while something refers to it,
    // and it cannot live on, because its deinitializer has already run.
    slang_endProgramWithError(
        "`__deinit` of class `%s` stored a reference to `this`, which is being destroyed",
        className);
}

// Adds one reference to `object` and returns the new count. A null reference is ignored.
inline int64_t slang_retainObject(SlangObjectHeader* object)
{
    if (!object)
        return 0;
    // A thread retains an object through a reference that it already holds, so the count
    // cannot drop to zero while the increment runs, and the increment needs no ordering
    // against the other operations on the object.
    return object->rc.fetch_add(1, std::memory_order_relaxed) + 1;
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
    // The thread that drops the last reference destroys the object, so its decrement has to
    // observe everything that other threads wrote to the object before they dropped theirs.
    int64_t count = header->rc.fetch_sub(1, std::memory_order_acq_rel) - 1;
    if (count == 0)
        slang_destroyObject(header, &slang_destroyObjectThunk<T, destroy>);
    return count;
}

// An array object, which a Slang `RuntimeArrayObject<T>` refers to, holds a number of elements
// that is fixed when the object is allocated. It begins with the header of a class instance, so
// `slang_retainObject` counts the references to it as well. The element count and the destroy
// function follow the header, and the elements follow those.
//
// A release of a class reference names the destroy function of the class. An array object has
// no class, so it remembers the destroy function that the compiler generated for its element
// type, and a release needs nothing but the reference.
struct SlangRuntimeArrayObjectHeader : SlangObjectHeader
{
    int64_t elementCount;
    SlangDestroyObjectFunc destroy;
};

template<typename T>
struct SlangRuntimeArrayObject : SlangRuntimeArrayObjectHeader
{
    // The elements begin at the first offset behind the header that suits their alignment.
    static size_t getElementsOffset()
    {
        return (sizeof(SlangRuntimeArrayObjectHeader) + alignof(T) - 1) / alignof(T) * alignof(T);
    }

    T* getElements()
    {
        return reinterpret_cast<T*>(reinterpret_cast<char*>(this) + getElementsOffset());
    }
};

// Allocates an array object with `count` elements of type `T`, with a reference count of one
// and with every element zero, which is what `allocRuntimeArrayObject` promises: the elements
// of a new object hold no references. `destroy` is the function that the compiler generated to
// destroy an array object with elements of type `T`.
template<typename T, void (*destroy)(SlangRuntimeArrayObject<T>*)>
inline SlangRuntimeArrayObject<T>* slang_allocRuntimeArrayObject(int64_t count)
{
    static_assert(
        alignof(T) <= alignof(std::max_align_t),
        "the allocator aligns an array object for every element type it supports");
    // The size of the object has to fit in `size_t`. A product that wraps would allocate less
    // memory than the loop below initializes, so we compare `count` with the largest count
    // whose size fits instead of computing the size first.
    const size_t elementsOffset = SlangRuntimeArrayObject<T>::getElementsOffset();
    if (count < 0 || uint64_t(count) > (~size_t(0) - elementsOffset) / sizeof(T))
    {
        slang_endProgramWithError(
            "an array object with %lld elements cannot be allocated",
            static_cast<long long>(count));
    }
    slang_getLiveObjectCounter().fetch_add(1, std::memory_order_relaxed);
    size_t size = elementsOffset + size_t(count) * sizeof(T);
    auto object = new (::operator new(size)) SlangRuntimeArrayObject<T>();
    object->elementCount = count;
    object->destroy = &slang_destroyObjectThunk<SlangRuntimeArrayObject<T>, destroy>;
    // `new T()` value-initializes an element: it sets the element to zero and then runs the
    // constructors of the C++ objects in it, which are the fields of type `String`.
    T* elements = object->getElements();
    for (int64_t i = 0; i < count; i++)
        new (elements + i) T();
    return object;
}

// Frees an array object whose counted references the compiler-generated destroy function has
// already released.
template<typename T>
inline void slang_freeRuntimeArrayObject(SlangRuntimeArrayObject<T>* object)
{
    slang_getLiveObjectCounter().fetch_sub(1, std::memory_order_relaxed);
    // The destructor of `T` releases what the IR does not count: the strings that fields of
    // type `String` hold.
    T* elements = object->getElements();
    for (int64_t i = 0; i < object->elementCount; i++)
        elements[i].~T();
    object->~SlangRuntimeArrayObject<T>();
    ::operator delete(object);
}

// Drops one reference to an array object and returns the new count. When that was the last
// reference, the object is destroyed with the function it was allocated with. A null reference
// is ignored.
inline int64_t slang_releaseRuntimeArrayObject(SlangRuntimeArrayObjectHeader* object)
{
    if (!object)
        return 0;
    // See `slang_releaseObject` for the ordering of the decrement.
    int64_t count = object->rc.fetch_sub(1, std::memory_order_acq_rel) - 1;
    if (count == 0)
        slang_destroyObject(object, object->destroy);
    return count;
}

// Returns whether `object` has exactly one reference, which is the one that the caller read
// `object` from. A null reference is not unique.
inline bool slang_isUniquelyReferenced(SlangObjectHeader* object)
{
    // A thread that dropped its reference may have written to the object before, and the
    // caller is about to use the object as its own, so the load has to observe those writes.
    return object && object->rc.load(std::memory_order_acquire) == 1;
}

// Returns the number of elements of an array object as a value of the integer type `TCount`.
template<typename TCount, typename T>
inline TCount slang_getRuntimeArrayObjectCount(SlangRuntimeArrayObject<T>* object)
{
    return TCount(object->elementCount);
}

// Returns the address of the element at `index` of an array object.
template<typename T, typename TIndex>
inline T* slang_getRuntimeArrayObjectElementPtr(SlangRuntimeArrayObject<T>* object, TIndex index)
{
    return object->getElements() + index;
}

// Moves the element at `index` out of an array object: returns its value and leaves the element
// as it was when the object was allocated, so that it holds no reference.
template<typename T, typename TIndex>
inline T slang_takeRuntimeArrayObjectElement(SlangRuntimeArrayObject<T>* object, TIndex index)
{
    T* element = object->getElements() + index;
    T value = std::move(*element);
    *element = T();
    return value;
}

// A reference to a COM interface is a raw pointer to the interface as well, and the compiler
// inserts the same `retain` and `release` operations for it. The object behind the interface
// counts its references itself, so the two functions below call its `addRef` and `release`,
// whether a Slang class or code outside the program implements the interface.

// Adds one reference to the object behind `comInterface`. A null reference is ignored.
template<typename TInterface>
inline void slang_retainComObject(TInterface* comInterface)
{
    if (comInterface)
        comInterface->addRef();
}

// Drops one reference to the object behind `comInterface`. A null reference is ignored.
template<typename TInterface>
inline void slang_releaseComObject(TInterface* comInterface)
{
    if (comInterface)
        comInterface->release();
}

// Returns whether the object behind `comInterface` has exactly one reference, which is the one
// that the caller read `comInterface` from. A null reference is not unique. The object reports
// its count only as the result of `addRef` and `release`, so the function adds a reference and
// drops it again.
template<typename TInterface>
inline bool slang_isComObjectUniquelyReferenced(TInterface* comInterface)
{
    if (!comInterface)
        return false;
    comInterface->addRef();
    return comInterface->release() == 1;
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
// The object therefore begins with its header, as an instance of any other class does, while a
// COM reference to it points at `comInterfaces`, which begins with the virtual table pointer that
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
