//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=SYSV): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WIN64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WINARM64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-pc-windows-msvc

// Checks the code that the LLVM back end emits for COM interfaces. A reference to a COM
// interface is a pointer to a pointer to a virtual table, and an object of a class that
// implements COM interfaces holds one such pointer for each interface behind its header, which
// is the layout of the host C++ back end. The `CHECK` lines follow what is the same for every
// target.
//
// A function of a virtual table is a C++ member function. The `SYSV` and `AARCH64` lines show
// that it has the convention of a C function whose first parameter is `this` under the System V
// convention of x86-64 and the convention of AArch64. The `WIN64` and `WINARM64` lines show the
// Microsoft conventions, where a member function returns every struct through memory, whose
// address follows `this` and is also the result.
//
// The unit tests `llvmComProgram`, `llvmComLibrary` and `llvmComHostCallable` call such methods
// on the host, between the code of this back end and the code of a C++ compiler; this test
// covers the conventions of the other targets.

// A struct of 8 bytes, which a C function returns in a register on every target.
struct Pair { float a; int b; }
// A struct of 24 bytes of floating-point values, which a C function returns through memory on
// x86-64 and in three registers on AArch64.
struct Double3 { double x, y, z; }

// The interface whose methods return and take the aggregates, which is where the conventions
// differ.
[COM("3F6A1C52-8B0D-4E97-A1C4-5D2E7F908B16")]
interface IShape
{
    int getId();
    Pair getPair();
    Double3 getDouble3();
    float3 getVector();
    float takePair(Pair p, int scale);
}

// The second interface of `Shape`, whose pointer is not at the start of the object.
[COM("9C4E7A21-05D3-4B68-B7F1-2A6C8E0D4F39")]
interface ILabel
{
    int getLabel();
}

// The base interface of `IScaledValue`.
[COM("D2B85F04-6E19-47A3-8C50-F31A9B7E2C6D")]
interface IValue
{
    int getValue();
}

// An interface whose virtual table begins with the methods of its base interface.
[COM("71E0D9B6-2F4A-4C85-93D7-B8A51C6E0F42")]
interface IScaledValue : IValue
{
    int scale(int factor);
}

// The class that implements two interfaces, so that its objects hold two pointers to virtual
// tables.
class Shape : IShape, ILabel
{
    int id;

    __init(int i) { id = i; }

    int getId() { return id; }
    Pair getPair() { return Pair(float(id), id); }
    Double3 getDouble3() { return Double3(double(id), 2.0, 3.0); }
    float3 getVector() { return float3(float(id), 2.0f, 3.0f); }
    float takePair(Pair p, int scale) { return p.a * float(scale + p.b); }
    int getLabel() { return id * 3; }
}

// The class has a table of the interfaces that a query finds, each with the offset of its
// pointer in the object. The first entry is `ISlangUnknown`, which is the first interface of
// the object.
// CHECK: @Shape.comInterfaces = private global [3 x <{ i32, i16, i16, [8 x i8], i64 }>]
// CHECK-SAME: <{ i32 0, i16 0, i16 0, [8 x i8] c"\C0\00\00\00\00\00\00F", i64 16 }>
// CHECK-SAME: <{ i32 -1672578527, i16 1491, i16 19304, [8 x i8] c"\B7\F1*l\8E\0DO9", i64 16 }>
// CHECK-SAME: <{ i32 1063918674, i16 -29939, i16 20119, [8 x i8] c"\A1\C4].\7F\90\8B\16", i64 24 }>

// The virtual table of each interface of the class begins with the three functions of
// `ISlangUnknown`, and has the methods of the interface in the order of their declarations.
// CHECK: @Shape.ILabel.vtable = private global <{ ptr, ptr, ptr, ptr }> <{ ptr @Shape.ILabel.queryInterface, ptr @Shape.ILabel.addRef, ptr @Shape.ILabel.release, ptr @Shape.ILabel.getLabel }>
// CHECK: @Shape.IShape.vtable = private global <{ ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr }> <{ ptr @Shape.IShape.queryInterface, ptr @Shape.IShape.addRef, ptr @Shape.IShape.release, ptr @Shape.IShape.getId, ptr @Shape.IShape.getPair, ptr @Shape.IShape.getDouble3, ptr @Shape.IShape.getVector, ptr @Shape.IShape.takePair }>

// A new object has the header of 16 bytes, the pointers to the two virtual tables, and the
// field.
// CHECK: call ptr @_slang_rt_alloc_object(i64 40, i64 8)
// CHECK-NEXT: getelementptr i8, ptr %{{[0-9]+}}, i32 16
// CHECK-NEXT: store ptr @Shape.ILabel.vtable
// CHECK-NEXT: getelementptr i8, ptr %{{[0-9]+}}, i32 24
// CHECK-NEXT: store ptr @Shape.IShape.vtable

// A reference to an interface of an object is the address of the pointer to the virtual table
// of that interface in the object, and a null reference to the object is a null reference to
// the interface.
[DllExport]
export IShape makeShape(int id)
{
    return new Shape(id);
}
// CHECK-LABEL: define private ptr @makeShape.{{[0-9]+}}(i32 %id)
// CHECK: %[[OBJECT:[0-9]+]] = call ptr @{{.*}}(i32 %id)
// CHECK-NEXT: %[[INTERFACE:[0-9]+]] = getelementptr i8, ptr %[[OBJECT]], i32 24
// CHECK-NEXT: icmp ne ptr %[[OBJECT]], null
// CHECK-NEXT: select i1 %{{[0-9]+}}, ptr %[[INTERFACE]], ptr null

[DllExport]
export ILabel makeLabel(int id)
{
    return new Shape(id);
}
// CHECK-LABEL: define private ptr @makeLabel.{{[0-9]+}}(i32 %id)
// CHECK: getelementptr i8, ptr %{{[0-9]+}}, i32 16

// A call of a method loads the address of the function from the virtual table, where the
// first method of the interface follows the three functions of `ISlangUnknown`, and passes
// the reference as `this`.
[DllExport]
export int callGetId(IShape shape)
{
    return shape.getId();
}
// CHECK-LABEL: define private i32 @callGetId.{{[0-9]+}}(ptr %shape)
// CHECK: %[[TABLE:[0-9]+]] = load ptr, ptr %shape
// CHECK-NEXT: %[[ENTRY:[0-9]+]] = getelementptr i8, ptr %[[TABLE]], i32 24
// CHECK-NEXT: %[[METHOD:[0-9]+]] = load ptr, ptr %[[ENTRY]]
// CHECK-NEXT: call i32 %[[METHOD]](ptr %shape)

// A struct of 8 bytes is the result in a register, except under the Microsoft conventions.
[DllExport]
export float callGetPair(IShape shape)
{
    return shape.getPair().a;
}
// SYSV-LABEL: define private float @callGetPair.{{[0-9]+}}(ptr %shape)
// SYSV: call i64 %{{[0-9]+}}(ptr %shape)
// WIN64-LABEL: define private float @callGetPair.{{[0-9]+}}(ptr %shape)
// WIN64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @callGetPair.{{[0-9]+}}(ptr %shape)
// AARCH64: call i64 %{{[0-9]+}}(ptr %shape)
// WINARM64-LABEL: define private float @callGetPair.{{[0-9]+}}(ptr %shape)
// WINARM64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})

// Under the System V convention, the address of a result in memory comes before `this`.
[DllExport]
export double callGetDouble3(IShape shape)
{
    return shape.getDouble3().y;
}
// SYSV-LABEL: define private double @callGetDouble3.{{[0-9]+}}(ptr %shape)
// SYSV: call void %{{[0-9]+}}(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, ptr %shape)
// WIN64-LABEL: define private double @callGetDouble3.{{[0-9]+}}(ptr %shape)
// WIN64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})
// AARCH64-LABEL: define private double @callGetDouble3.{{[0-9]+}}(ptr %shape)
// AARCH64: call [3 x double] %{{[0-9]+}}(ptr %shape)
// WINARM64-LABEL: define private double @callGetDouble3.{{[0-9]+}}(ptr %shape)
// WINARM64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})

// A vector is the struct of its elements.
[DllExport]
export float callGetVector(IShape shape)
{
    return shape.getVector().z;
}
// SYSV-LABEL: define private float @callGetVector.{{[0-9]+}}(ptr %shape)
// SYSV: call { double, float } %{{[0-9]+}}(ptr %shape)
// WIN64-LABEL: define private float @callGetVector.{{[0-9]+}}(ptr %shape)
// WIN64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @callGetVector.{{[0-9]+}}(ptr %shape)
// AARCH64: call [3 x float] %{{[0-9]+}}(ptr %shape)
// WINARM64-LABEL: define private float @callGetVector.{{[0-9]+}}(ptr %shape)
// WINARM64: call ptr %{{[0-9]+}}(ptr %shape, ptr %{{[0-9]+}})

// A parameter follows `this` as it follows the first parameter of a C function.
[DllExport]
export float callTakePair(IShape shape, Pair p)
{
    return shape.takePair(p, 2);
}
// CHECK-LABEL: define private float @callTakePair.{{[0-9]+}}(ptr %shape, ptr %p)
// CHECK: call float %{{[0-9]+}}(ptr %shape, i64 %{{[0-9]+}}, i32 2)
// WIN64-LABEL: define private float @callTakePair.{{[0-9]+}}(ptr %shape, ptr %p)
// WIN64: call float %{{[0-9]+}}(ptr %shape, i64 %{{[0-9]+}}, i32 2)

// The virtual table of an interface begins with the virtual table of its base interface, so
// the method of the base interface is the first one after the functions of `ISlangUnknown`.
[DllExport]
export int callScale(IScaledValue scaled)
{
    return scaled.getValue() + scaled.scale(3);
}
// CHECK-LABEL: define private i32 @callScale.{{[0-9]+}}(ptr %scaled)
// CHECK: getelementptr i8, ptr %{{[0-9]+}}, i32 24
// CHECK: call i32 %{{[0-9]+}}(ptr %scaled)
// CHECK: getelementptr i8, ptr %{{[0-9]+}}, i32 32
// CHECK: call i32 %{{[0-9]+}}(ptr %scaled, i32 3)

// A reference to an interface is a reference to its base interface as it is. The function
// returns a reference that the caller owns, so it counts one more reference, which it does
// through the virtual table of the object.
[DllExport]
export IValue asValue(IScaledValue scaled)
{
    return scaled;
}
// CHECK-LABEL: define private ptr @asValue.{{[0-9]+}}(ptr %scaled)
// CHECK: call void @_retainComObject(ptr %scaled)
// CHECK-NEXT: ret ptr %scaled

[DllExport]
export void keepShape(IShape shape, out IShape result)
{
    result = shape;
}
// CHECK-LABEL: define private void @keepShape.{{[0-9]+}}(ptr %shape, ptr noalias writeonly %result)
// CHECK: call void @_retainComObject(ptr %shape)
// CHECK-NEXT: store ptr %shape, ptr %result

// A function of a virtual table finds the object from `this`, the address of the pointer to
// the virtual table in the object. A query looks the interface up in the table of the class,
// and the two counting functions return the new count of the object.
// CHECK-LABEL: define private i32 @Shape.ILabel.queryInterface(ptr %0, ptr %1, ptr %2)
// CHECK: %[[QUERIED:[0-9]+]] = getelementptr i8, ptr %0, i64 -16
// CHECK-NEXT: call i32 @_slang_rt_query_com_interface(ptr %[[QUERIED]], ptr @Shape.comInterfaces, i64 3, ptr %1, ptr %2)
// CHECK-LABEL: define private i32 @Shape.ILabel.addRef(ptr %0)
// CHECK: getelementptr i8, ptr %0, i64 -16
// CHECK-NEXT: call i64 @_retainObject(ptr %{{[0-9]+}})
// CHECK-NEXT: trunc i64 %{{[0-9]+}} to i32
// CHECK-LABEL: define private i32 @Shape.ILabel.release(ptr %0)
// CHECK: getelementptr i8, ptr %0, i64 -16
// CHECK-NEXT: call i64 @_releaseObject(ptr %{{[0-9]+}}, ptr @{{.*}})
// CHECK-NEXT: trunc i64 %{{[0-9]+}} to i32
// CHECK-LABEL: define private i32 @Shape.ILabel.getLabel(ptr %0)
// CHECK: getelementptr i8, ptr %0, i64 -16
// CHECK-LABEL: define private i32 @Shape.IShape.getId(ptr %0)
// CHECK: getelementptr i8, ptr %0, i64 -24

// A method has the convention of a C function whose first parameter is `this`, except under
// the Microsoft conventions, where it takes the address of the memory for a result of a struct
// type after `this` and returns that address.
// SYSV-LABEL: define private i64 @Shape.IShape.getPair(ptr %0)
// SYSV-LABEL: define private void @Shape.IShape.getDouble3(ptr sret([24 x i8]) align 8 %0, ptr %1)
// SYSV-LABEL: define private { double, float } @Shape.IShape.getVector(ptr %0)
// SYSV-LABEL: define private float @Shape.IShape.takePair(ptr %0, i64 %1, i32 %2)

// AARCH64-LABEL: define private i64 @Shape.IShape.getPair(ptr %0)
// AARCH64-LABEL: define private [3 x double] @Shape.IShape.getDouble3(ptr %0)
// AARCH64-LABEL: define private [3 x float] @Shape.IShape.getVector(ptr %0)
// AARCH64-LABEL: define private float @Shape.IShape.takePair(ptr %0, i64 %1, i32 %2)

// WIN64-LABEL: define private ptr @Shape.IShape.getPair(ptr %0, ptr %1)
// WIN64: ret ptr %1
// WIN64-LABEL: define private ptr @Shape.IShape.getDouble3(ptr %0, ptr %1)
// WIN64: ret ptr %1
// WIN64-LABEL: define private ptr @Shape.IShape.getVector(ptr %0, ptr %1)
// WIN64: store <3 x float> %{{[0-9]+}}, ptr %1
// WIN64-NEXT: ret ptr %1
// WIN64-LABEL: define private float @Shape.IShape.takePair(ptr %0, i64 %1, i32 %2)

// WINARM64-LABEL: define private ptr @Shape.IShape.getPair(ptr %0, ptr %1)
// WINARM64: ret ptr %1
// WINARM64-LABEL: define private ptr @Shape.IShape.getDouble3(ptr %0, ptr %1)
// WINARM64: ret ptr %1
// WINARM64-LABEL: define private ptr @Shape.IShape.getVector(ptr %0, ptr %1)
// WINARM64: store <3 x float> %{{[0-9]+}}, ptr %1
// WINARM64-NEXT: ret ptr %1
// WINARM64-LABEL: define private float @Shape.IShape.takePair(ptr %0, i64 %1, i32 %2)
