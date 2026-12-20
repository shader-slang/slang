#ifndef SLANG_CPP_HOST_PRELUDE_H
#define SLANG_CPP_HOST_PRELUDE_H

#include "../source/slang-rt/slang-rt.h"
#include "slang-com-helper.h"
#include "slang-cpp-types.h"
#include "slang-host-object-runtime.h"

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#include <type_traits>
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

// A shared library releases the references that its global variables hold when the process
// unloads it and keeps running, and not when the process ends. The loader of Windows calls the
// `DllMain` of a library for both, with the reason `DLL_PROCESS_DETACH` (0), and passes a
// reserved pointer that is null for the unload. The macro defines that `DllMain`, which calls
// `RELEASE_FUNC`, the function that the compiler generated to release the references. The C
// runtime library calls `DllMain` before it shuts down, so the deinitializers that run can
// still print. The loaders of the other platforms do not tell a library why its finalizers
// run, so the compiler generates no such function there and does not use the macro.
#if defined(_WIN32)
#define SLANG_PRELUDE_RELEASE_GLOBAL_VARIABLES_ON_UNLOAD(RELEASE_FUNC)            \
    extern "C" int __stdcall DllMain(void*, unsigned long reason, void* reserved) \
    {                                                                             \
        if (reason == 0 && !reserved)                                             \
            RELEASE_FUNC();                                                       \
        return 1;                                                                 \
    }
#endif

using namespace Slang;

template<typename TResult, typename... Args>
using Slang_FuncType = TResult(SLANG_MCALL*)(Args...);

// The object header of a Slang `class` instance and the functions that count its references
// are in `slang-host-object-runtime.h`, which the functions that the LLVM back end calls are
// compiled from as well. The functions below add what host C++ needs on top of them: the
// allocation of an instance as a C++ object, array objects, and COM interfaces.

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
    // to one, and the virtual table pointers of `comInterfaces`.
    return new T();
}

// Frees an instance whose counted references the compiler-generated destroy function has
// already released.
template<typename T>
inline void slang_freeObject(T* object)
{
    slang_getLiveObjectCounter().fetch_sub(1, std::memory_order_relaxed);
    // The IR counts every reference that a field holds, a string included, so the fields have
    // nothing left to release and `delete` only frees the memory.
    delete object;
}

// Adapts `destroy`, the destroy function of class `T`, to a function that takes the object
// header, so that `slang_destroyObject` can run the destroy function of any class.
template<typename T, void (*destroy)(T*)>
inline void slang_destroyObjectThunk(SlangObjectHeader* object)
{
    destroy(static_cast<T*>(object));
}

// Drops one reference to `object`, an instance of class `T`, and returns the new count. When
// that was the last reference, the object is destroyed with `destroy`, the destroy function
// that the compiler generated for `T`. A null reference is ignored.
template<typename T, void (*destroy)(T*)>
inline int64_t slang_releaseObject(T* object)
{
    return slang_releaseObject(object, &slang_destroyObjectThunk<T, destroy>);
}

// An array object with elements of type `T`. It begins with a `SlangRuntimeArrayObjectHeader`
// (`slang-host-object-runtime.h`), and the elements follow the header.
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
    const size_t size = slang_getRuntimeArrayObjectSize(
        count,
        SlangRuntimeArrayObject<T>::getElementsOffset(),
        sizeof(T));
    slang_getLiveObjectCounter().fetch_add(1, std::memory_order_relaxed);
    auto object = new (::operator new(size)) SlangRuntimeArrayObject<T>();
    object->elementCount = count;
    object->destroy = &slang_destroyObjectThunk<SlangRuntimeArrayObject<T>, destroy>;
    // `new T()` value-initializes an element, which sets it to zero.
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
    // The IR counts every reference that an element holds, a string included, so the elements
    // have nothing left to release.
    static_assert(
        std::is_trivially_destructible<T>::value,
        "the elements of an array object need no destructor");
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
    return slang_releaseObject(object, object->destroy);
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
