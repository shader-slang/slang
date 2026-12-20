//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu -fvk-use-scalar-layout
//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu -fvk-use-dx-layout

// A layout option changes the layout of the memory of the program, and not the layout that
// native code expects. These two options do not round the size of `Inner` up to its
// alignment, so in the memory of the program `z` follows `b` at offset 5 and `Outer` has 24
// bytes. In C, `Inner` has 8 bytes, `z` is at offset 8, `p` at 16 and `q` at 24, and `Outer`
// has 32 bytes, which is the copy that crosses the boundary.

struct Inner
{
    int a;
    uint8_t b;
}

struct Outer
{
    Inner inner;
    uint8_t z;
    int64_t p;
    int64_t q;
}

__extern_cpp int64_t nativeSum(Outer o);
__extern_cpp Outer nativeMake();

// Passes an `Outer` to native code. The function copies `z` from offset 5 of its variable to
// offset 8 of the copy that it passes, and the two fields behind `z` to the offsets 16 and 24.
export __extern_cpp int64_t passOuter(int a, uint8_t b, uint8_t z, int64_t p, int64_t q)
// CHECK: define i64 @passOuter(
// CHECK: %[[COPY:[0-9]+]] = alloca i8, i32 32, align 8
// CHECK: %[[COPY_Z:[0-9]+]] = getelementptr i8, ptr %[[COPY]], i32 8
// CHECK: %[[VALUE_Z:[0-9]+]] = getelementptr i8, ptr %{{[0-9]+}}, i32 5
// CHECK: call void @llvm.memcpy.inline.p0.p0.i32(ptr align 1 %[[COPY_Z]], ptr align 1 %[[VALUE_Z]], i32 1, i1 false)
// CHECK: getelementptr i8, ptr %[[COPY]], i32 16
// CHECK: getelementptr i8, ptr %[[COPY]], i32 24
// CHECK: call i64 @nativeSum(ptr byval([32 x i8]) align 8 %[[COPY]])
{
    Outer o;
    o.inner.a = a;
    o.inner.b = b;
    o.z = z;
    o.p = p;
    o.q = q;
    return nativeSum(o);
}

// Reads the last three fields of an `Outer` that native code returns. The function copies `z`
// from offset 8 of the returned value to offset 5 of its variable.
export __extern_cpp int64_t readOuter()
// CHECK: define i64 @readOuter()
// CHECK: %[[RESULT:[0-9]+]] = alloca i8, i32 32, align 8
// CHECK: call void @nativeMake(ptr sret([32 x i8]) align 8 %[[RESULT]])
// CHECK: %[[VARIABLE_Z:[0-9]+]] = getelementptr i8, ptr %{{[0-9]+}}, i32 5
// CHECK: %[[RESULT_Z:[0-9]+]] = getelementptr i8, ptr %[[RESULT]], i32 8
// CHECK: call void @llvm.memcpy.inline.p0.p0.i32(ptr align 1 %[[VARIABLE_Z]], ptr align 1 %[[RESULT_Z]], i32 1, i1 false)
// CHECK: getelementptr i8, ptr %[[RESULT]], i32 16
// CHECK: getelementptr i8, ptr %[[RESULT]], i32 24
{
    Outer o = nativeMake();
    return int64_t(o.z) + o.p + o.q;
}
