#ifndef SLANG_HOST_OBJECT_RUNTIME_H
#define SLANG_HOST_OBJECT_RUNTIME_H

// This file defines the object header and the reference counting of Slang `class` instances
// for host code. Both back ends that generate host code use it, so that the header of an object
// has one layout and the object one behavior: host C++ includes it through the host C++ prelude
// (`slang-cpp-host-prelude.h`), and `slang-rt` compiles it into the functions that the code of
// the LLVM back end calls (`slang-rt-object.h`). The LLVM back end counts references in the
// generated code itself, with the IR form of `slang_retainObject`, `slang_releaseObject` and
// `slang_isUniquelyReferenced` below (`lowerClassTypes` in slang-ir-lower-class-types.cpp), so
// a change of those functions or of the header has to be made there as well.

#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Slang `class` instances are reference counted explicitly: the compiler inserts `retain` and
// `release` operations (see `insertExplicitOwnership`), so generated code holds class references
// as raw pointers and calls the functions below.
//
// An instance of an ordinary Slang class, which is every class that the compiler supports
// today, begins with a `SlangObjectHeader`: the reference count, followed by a pointer that is
// reserved for run-time type information. We use this layout on every back end that supports
// such classes, so that the count and the type of an object sit at the same offsets whichever
// back end produced the code that uses it. The layout belongs to this file and not to the
// IR: `retain`, `release` and `freeObject` do not say where the count of an object is, so a
// class that has to follow the object model of another ecosystem can be given a layout of its
// own.
//
// The count is atomic, so that the references to one object can be retained and released on
// different threads, as the COM references that a program hands to its host can be.
//
// Generated code does not need run-time type information yet. A class has no subclasses, so the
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

// What `slang_destroyObject` keeps track of on each thread: how deeply its calls are nested,
// and the objects whose destruction it has put off, the one queued last first.
struct SlangDestroyState
{
    int depth = 0;

    // The queue is a linked list that borrows the two fields of the header of each queued
    // object: `rc` holds the pointer to the object that was queued before it, and `rtti` holds
    // the destroy function to run on the object. Nothing refers to a queued object any more,
    // and its destroy function has not started, so nothing else reads its header.
    //
    // `rtti` is free to borrow because no code stores type information in it yet. When the
    // type information of a class exists, it holds the destroy function of the class, and the
    // queue reads the function from there and no longer overwrites `rtti`.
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
    // The header of a queued object holds the link of the queue in `rc` and the destroy
    // function of the object in `rtti` (see `SlangDestroyState::pending`).
    SlangObjectHeader* object = state.pending;
    state.pending = (SlangObjectHeader*)intptr_t(object->rc.load(std::memory_order_relaxed));
    reinterpret_cast<SlangDestroyObjectFunc>(object->rtti)(object);
}

// Runs `destroy` on an object whose last reference was released, and destroys the objects that
// this releases in turn, such as the rest of a long linked list. The stack does not overflow
// however long the chain is, except for the objects that `slang_endDeinit` has to destroy
// inside a deinitializer.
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
        // The queue borrows the header of the object as its list node: `rc` takes the link to
        // the next queued object, and `rtti` takes the destroy function to run on this one
        // (see `SlangDestroyState::pending`).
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
    //
    // These objects are destroyed inside the call of this deinitializer, because the object
    // cannot be freed before them. The bound of `slang_destroyObject` is for the objects that
    // a destroy function releases, so it does not cover them: when the deinitializer of such
    // an object wraps its own `this` in the same way, the calls nest as deep as the program
    // makes them, as in any recursion of the program.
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

// Drops one reference to `object` and returns the new count. When that was the last reference,
// the object is destroyed with `destroy`. A null reference is ignored.
inline int64_t slang_releaseObject(SlangObjectHeader* object, SlangDestroyObjectFunc destroy)
{
    if (!object)
        return 0;
    // The thread that drops the last reference destroys the object, so its decrement has to
    // observe everything that other threads wrote to the object before they dropped theirs.
    int64_t count = object->rc.fetch_sub(1, std::memory_order_acq_rel) - 1;
    if (count == 0)
        slang_destroyObject(object, destroy);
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

// An array object, which a Slang `RuntimeArrayObject<T>` refers to, holds a number of elements
// that is fixed when the object is allocated. It begins with the header of a class instance, so
// the functions above count the references to it as well. The element count and the destroy
// function follow the header, and the elements follow those, at the first offset that suits
// their alignment.
//
// A release of a class reference names the destroy function of the class. An array object has
// no class, so it remembers the destroy function that the compiler generated for its element
// type, and a release needs nothing but the reference.
//
// The LLVM back end reads the element count and the destroy function in the generated code
// itself (`lowerClassTypes` in slang-ir-lower-class-types.cpp), so a change of this struct has
// to be made there as well.
struct SlangRuntimeArrayObjectHeader : SlangObjectHeader
{
    int64_t elementCount;
    SlangDestroyObjectFunc destroy;
};

// Returns the size in bytes of an array object with `count` elements of `elementSize` bytes
// each, whose first element is `elementsOffset` bytes behind the start of the object. A count
// that is negative, or whose object size does not fit in `size_t`, ends the program with an
// error.
inline size_t slang_getRuntimeArrayObjectSize(
    int64_t count,
    size_t elementsOffset,
    size_t elementSize)
{
    // A product that wraps would allocate less memory than the allocator initializes, so we
    // compare `count` with the largest count whose size fits instead of computing the size
    // first. Elements without a size take no room, however many there are.
    if (count < 0 ||
        (elementSize != 0 && uint64_t(count) > (~size_t(0) - elementsOffset) / elementSize))
    {
        slang_endProgramWithError(
            "an array object with %lld elements cannot be allocated",
            static_cast<long long>(count));
    }
    return elementsOffset + size_t(count) * elementSize;
}

#endif
