//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -experimental-feature

// Checks the code that the LLVM back end generates for a class. The compiler lowers the class
// to a struct that begins with the object header and a reference to a pointer
// (`lowerClassTypes`), so the generated code counts references itself, with atomic
// instructions in functions of the module, and calls `slang-rt` only to allocate and free an
// object, to destroy an object whose last reference is gone, and to check an object after its
// `__deinit`.

import slang.collections;

// A class with one field, whose offset the test checks, and with a deinitializer, so that its
// destroy function has the calls around `__deinit`.
class Counter
{
    int value;
    __init(int v) { value = v; }
    __deinit { value = 0; }
}

export __extern_cpp int main()
{
    Counter first = new Counter(1);
    Counter second = first;
    int result = first.value + second.value;
    if (__isUniquelyReferenced(first))
        result = 0;
    return result + second.value;
}

// The object is the 16 bytes of the header and the `int`, rounded up to the alignment of the
// header.
// CHECK-DAG: call ptr @_slang_rt_alloc_object(i64 24, i64 8)

// The field follows the header.
// CHECK-DAG: getelementptr i8, ptr %{{.*}}, i32 16

// The two functions return the new count, which the `addRef` and the `release` of a COM
// interface that a class implements return in turn.
// CHECK-DAG: define private i64 @_retainObject(ptr
// CHECK-DAG: atomicrmw add ptr %{{.*}}, i64 1 monotonic, align 8

// CHECK-DAG: define private i64 @_releaseObject(ptr %{{.*}}, ptr
// CHECK-DAG: atomicrmw sub ptr %{{.*}}, i64 1 acq_rel, align 8
// CHECK-DAG: call void @_slang_rt_destroy_object(ptr %{{.*}}, ptr %{{.*}})

// CHECK-DAG: define private i1 @_isUniquelyReferenced(ptr
// CHECK-DAG: load atomic i64, ptr %{{.*}} acquire, align 8

// The destroy function of the class holds one reference while the deinitializer runs.
// CHECK-DAG: store atomic i64 1, ptr %{{.*}} monotonic, align 8
// CHECK-DAG: call void @_slang_rt_end_deinit(ptr %{{.*}}, ptr
// CHECK-DAG: call void @_slang_rt_free_object(ptr
