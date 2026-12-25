//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -experimental-feature

// Checks the code that the LLVM back end generates for an array object and for a `String`,
// which is a reference to an array object of bytes. The compiler lowers an array object to a
// struct that begins with the header of an array object, with the elements behind it, and a
// reference to a pointer (`lowerClassTypes`). The generated code reads the element count,
// addresses the elements and counts the references itself, and calls `slang-rt` only to
// allocate and free an object and to destroy one whose last reference is gone.

import slang.collections;

[noinline]
int64_t sum(RuntimeArrayObject<int64_t> values)
{
    int64_t result = 0;
    for (int i = 0; i < values.getCount(); i++)
        result += values[i];
    return result;
}

[noinline]
int lengthOf(String text)
{
    return text.length;
}

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    let values = new RuntimeArrayObject<int64_t>(argc + 2);
    values[1] = 5;
    let bytes = new RuntimeArrayObject<uint8_t>(argc);
    String text = argv[0];
    return int(sum(values)) + bytes.getCount() + lengthOf(text);
}

// The header of an array object is 32 bytes: the object header, the element count and the
// destroy function. The elements follow it, and the object is aligned like the header. The
// generated code passes the allocator the count, the offset of the first element, the size of
// an element, the alignment of the object, and the function that destroys the object.
// CHECK-DAG: call ptr @_slang_rt_alloc_array_object(i64 %{{.*}}, i64 32, i64 8, i64 8, ptr @{{.*}}destroyRuntimeArrayObject{{.*}})
// CHECK-DAG: call ptr @_slang_rt_alloc_array_object(i64 %{{.*}}, i64 32, i64 1, i64 8, ptr @{{.*}}destroyRuntimeArrayObject{{.*}})

// The element count follows the object header, and the first element follows the header of the
// array object.
// CHECK-DAG: getelementptr i8, ptr %{{.*}}, i32 16
// CHECK-DAG: getelementptr i8, ptr %{{.*}}, i32 32

// A release reads the destroy function that the object remembers, and counts like the release
// of a class reference.
// CHECK-DAG: define private void @_releaseRuntimeArrayObject(ptr
// CHECK-DAG: getelementptr i8, ptr %{{.*}}, i32 24
// CHECK-DAG: call void @_releaseObject(ptr %{{.*}}, ptr %{{.*}})
// CHECK-DAG: atomicrmw sub ptr %{{.*}}, i64 1 acq_rel, align 8
// CHECK-DAG: call void @_slang_rt_destroy_object(ptr %{{.*}}, ptr %{{.*}})

// The destroy function of an array object frees the object.
// CHECK-DAG: call void @_slang_rt_free_object(ptr

// A `String` is made by the function of the module that copies bytes into a new array object.
// CHECK-DAG: define private ptr @_makeStringFromBytes(ptr %{{.*}}, i64
// CHECK-DAG: define private i64 @_getStringLength(ptr
