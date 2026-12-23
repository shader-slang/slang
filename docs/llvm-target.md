Slang LLVM Targets
==================

The LLVM targets are capable of creating LLVM IR and object code for arbitrary
target triples (`<machine>-<vendor>-<os>`, e.g. `x86_64-unknown-linux`). This
allows for highly performant and debuggable Slang code on almost any platform,
as long as an LLVM backend exists for it.

The current state is highly experimental and there are many missing features.
The feature also focuses heavily on CPUs for now.

## Targets

The HOST / SHADER split from the [CPU target](cpu-target.md) applies here as well.

The following targets always use LLVM:
* `llvm-ir` / `SLANG_HOST_LLVM_IR` generates LLVM IR in the text representation, suitable for free-standing functions.
* `llvm-shader-ir` / `SLANG_SHADER_LLVM_IR` generates LLVM IR for compute shader entry points.

The following targets use LLVM when `-emit-cpu-via-llvm` or `EmitCPUMethod=SLANG_EMIT_CPU_VIA_LLVM` is specified:
* `host-object-code` / `SLANG_HOST_OBJECT_CODE` generates position-independent object code, which can be
linked into an executable or a static or dynamic library.
* `shader-object-code` / `SLANG_OBJECT_CODE` generates object code for compute shader entry points.
* `SLANG_HOST_HOST_CALLABLE` and `SLANG_SHADER_HOST_CALLABLE` JIT compile the module.
* `exe` / `SLANG_HOST_EXECUTABLE` and `sharedlib` / `SLANG_HOST_SHARED_LIBRARY` generate object code and
link it into an executable or a shared library for the machine that runs the Slang compiler. See
[Executables and shared libraries](#executables-and-shared-libraries).

For compiling to platforms other than the current CPU running the
Slang compiler, the following options are provided:

* `-llvm-target-triple <target-triple>`. The default is the host machine's triple.
* `-llvm-cpu <cpu-name>` sets the target CPU, similar to Clang's `-mcpu=<cpu-name>`.
* `-llvm-features <features>` sets the available features, similar to LLC's `-mattr=<features>`.

## Capabilities

The [capability](user-guide/a4-02-reference-capability-atoms.md) of a target that uses LLVM tells a HOST target from a SHADER target:

* `cpu_host_llvm` is the capability of the HOST targets: `llvm-ir`, `host-object-code`,
`SLANG_HOST_HOST_CALLABLE`, `exe` and `sharedlib`.
* `cpu_kernel_llvm` is the capability of the SHADER targets: `llvm-shader-ir`,
`shader-object-code` and `SLANG_SHADER_HOST_CALLABLE`.

A target in these lists that does not use LLVM, such as `exe` without `-emit-cpu-via-llvm`, is
compiled as C++ and has the capability `cpu_host_cpp` or `cpu_kernel_cpp` instead.

The capability `llvm` covers both LLVM capabilities. The capability `cpu_host` covers
`cpu_host_llvm` and `cpu_host_cpp`, the capability of host code that Slang emits as C++, so a
declaration with `[require(cpu_host)]` is for host code of either backend.

## Features

* Compile stand-alone programs in Slang for platforms supported by LLVM
* Focus on memory layout correctness: type layouts such as the scalar layout are handled correctly
* Does not depend on external compilers. Only the `exe` and `sharedlib` targets use an external tool: the C++ compiler of the host links the image.
* Builds the programs that the C++ based [CPU target](cpu-target.md) builds: the HOST targets support classes, strings, the containers of the `collections` module, COM interfaces, and `[DllImport]` and `[DllExport]` functions, with the same object layout and the same calling convention as that target. The tests of Slang that build and run a host program run on both backends.
* Works well with debuggers!

## Standalone programs

You can write functions decorated with `export` to make them visible from the
resulting object code, and `__extern_cpp` to unmangle their names. So, for a
standalone Slang application, the entry point is:

```slang
export __extern_cpp int main(int argc, NativeString* argv)
{
    // Do whatever you want here!
    return 0;
}
```

`main` is either `int main()` or `int main(int argc, NativeString* argv)`. With
`-emit-cpu-via-llvm`, the `exe` target reports an error for any other signature,
because the startup code calls `main` in one of these two ways. Without that
option, Slang does not check the signature, and the C++ compiler that builds the
executable decides what it accepts.

To cross-compile, use `-llvm-target-triple <target-triple>` with
`-target host-object-code`, and use a compiler or linker for that platform to
turn the object file into an executable, e.g. with `clang main.o -o main.exe`.

### Executables and shared libraries

`-target exe -emit-cpu-via-llvm` and `-target sharedlib -emit-cpu-via-llvm` link
the object code into an image for the machine that runs the Slang compiler. Slang
uses the C++ compiler that it finds on that machine as the linker driver. It is
the same compiler that builds these targets from the C++ code that Slang emits
without `-emit-cpu-via-llvm`.

* On Windows, the image does not link the C runtime library. It depends only on
`slang-rt`, which provides the functions of the C library that the generated
code refers to, such as `printf` and `sin`. The image has its own entry point.
In an executable, the entry point runs the initializers of the global variables,
calls `main`, and ends the process with the value that `main` returns. In a
shared library, the entry point runs the initializers when the library is
loaded. The link requires the Visual Studio toolchain.
* On Linux and macOS, the image links the C library of the system, whose startup
code runs the initializers of the global variables and calls `main`. The image
depends on `slang-rt` only when it uses one of its functions.

A shared library exports the functions that are marked `[DllExport]`, each
under the name of its declaration. `export` and `__extern_cpp` decide the
linkage and the name of a function inside the image, and do not export the
function. An entry point is not exported either. The C++ targets treat `export`
and `__extern_cpp` in the same way; they still export an entry point, because
the code that loads a `shader-sharedlib` library finds its entry points by name.

```slang
// The code that loads the library finds `scale` by its name.
[DllExport]
float scale(float value)
{
    return value * 2.0f;
}

// `helper` keeps its name in the object code, and the library does not export it.
export __extern_cpp float helper(float value)
{
    return value + 1.0f;
}
```

An executable exports its `[DllExport]` functions as well (see
[Exported functions](#exported-functions)).

On Linux and macOS, a shared library also shows the other functions that are
visible outside the module to the code that loads it, because the object code
gives them the default visibility. Code should not depend on that: a library
for Windows does not show them, and neither does a library that the C++ targets
build.

The export of global variables is not supported yet. A library for Windows
exports none. On Linux and macOS, a variable that is visible outside the module
and whose initializer is not a constant is visible to other images, but only as
a side effect of how the object code defines such a variable, so code should not
depend on it.

### Classes

The HOST targets support `class`. `new` allocates an instance on the heap, and
the generated code counts the references to the instance, and runs `__deinit`
and frees the instance when the last reference is gone, as the code of the C++
based [CPU target](./cpu-target.md) does. An instance begins with an object
header that holds the reference count, and the header is the same on both
backends. The fields of the class follow the header in the C layout (see
[Memory layout](#memory-layout)), as they do on the C++ based target, so a
field has the same offset on both backends: a `float` field behind a `float3`
field is 12 bytes behind it.

The generated code counts references inline. It calls `slang-rt` to allocate,
destroy and free an instance, so an image that uses a class depends on
`slang-rt` on every platform.

An instance has to be destroyed by code of the backend that created it. The
code that gives up the last reference destroys and frees the instance with the
functions of its own backend: those of `slang-rt` here, and `new` and `delete`
on the C++ based target. A reference to an instance therefore must not pass
between an image of this target and an image of the C++ based target. A
reference to a [COM interface](#com-interfaces) that the class implements may
pass between them: `addRef` and `release` are functions of the virtual table of
the instance, so the image that created the instance counts the references and
destroys it, whichever image gives up the last one.

JIT compiled code takes the functions of `slang-rt` from the
process if it provides them, and otherwise from the `slang-rt` library, which
the compiler loads with the shared library loader of the global session
(`IGlobalSession::setSharedLibraryLoader`), as it loads `slang-llvm`.

### Array objects and strings

The HOST targets support `RuntimeArrayObject<T>`, the `String` type, and the
containers of the `collections` module, which keep their elements in array
objects. The generated code counts the references to an array object as it
counts the references to an instance of a class. An array object begins with
the same header on both backends: an object header, the number of elements, and
the function that destroys the object. The elements follow the header in the
C layout (see [Memory layout](#memory-layout)), as they do on the C++ based
target, so an array of `float3` holds 12 bytes for each element on both
backends.

A `String` is a reference to an array object that holds the bytes of the
string and a zero byte behind them, and the empty string is the null reference.
The SHADER targets have no objects, so a `String` is a `NativeString` there:
the pointer to the bytes of a string literal.

### Global variables that hold references

A global variable whose type is a class, an array object or a `String`, or a
struct, array or `Optional` that holds one, keeps its reference until the
variable is assigned. The variable can be a `static` variable of a module, of a
type or of a function. The generated code never releases these references by
itself, neither when the process ends nor when a shared library or host-callable
code is unloaded while the process keeps running. An object that a global
variable still refers to then is not destroyed: its `__deinit` does not run, and
its memory is not returned. The rule is the same on the C++ based
[CPU target](./cpu-target.md).

Code that needs such an object destroyed assigns the variable before it ends.
A program does so before `main` returns:

```slang
class Log
{
    __deinit { printf("closed\n"); }
}

static Optional<Log> gLog = new Log();

export __extern_cpp int main()
{
    gLog = none; // Prints "closed". Without this line, the program prints nothing.
    return 0;
}
```

A library exports a function that does so, as C libraries do, and its host
calls the function before it unloads the library:

```slang
static Optional<Log> gLog = none;

[DllExport]
export void log_open() { gLog = new Log(); }

// Destroys the objects that the global variables of the library refer to.
[DllExport]
export void log_shutdown() { gLog = none; }
```

The host calls `log_shutdown` before `FreeLibrary` or `dlclose`. The host of
host-callable code calls such a function before it releases the last reference
to the `ISlangSharedLibrary` of the code.

A variable of an `Optional` type gives up its reference when it is assigned
`none`, and a `String` variable when it is assigned the empty string. The
assignment takes away only the reference of the variable: an object that the
host or another object still refers to lives on.

### COM interfaces

The HOST targets support interfaces that are marked `[COM]`, and classes that
implement them:

```slang
[COM("3F6A1C52-8B0D-4E97-A1C4-5D2E7F908B16")]
interface IShape
{
    float getArea();
}

class Square : IShape
{
    float side;
    float getArea() { return side * side; }
}
```

A reference to a COM interface is a pointer to a pointer to a virtual table,
which is what a pointer to a C++ class with virtual functions is. The table
begins with `queryInterface`, `addRef` and `release`, followed by the methods of
the base interface and then the methods of the interface, in the order of their
declarations. Native code and Slang code can therefore implement an interface
for each other, and a reference can be a parameter or the result of a
`[DllImport]` or `[DllExport]` function.

A method follows the calling convention of a C++ member function. On Linux and
macOS, that is the [C calling convention](#c-calling-convention) with the
reference as the first parameter. On Windows, a method differs from a C
function in how it returns a struct, a vector, a matrix or a tuple: whatever
the size of the value is, the caller passes the address of memory for it after
the reference, and the method returns that address. A method returns an array
as it returns a struct whose only field is that array, which is what the array
type of the C++ based target is.

An instance of a class that implements COM interfaces holds one pointer to a
virtual table for each interface, between its object header and its fields, as
it does on the C++ based target. A reference to an interface of the instance is
the address of that pointer, and the references through every interface are
counted in the object header. `queryInterface` finds each interface of the
class and `ISlangUnknown`; `slang-rt` implements the search.

* A COM interface has at most one base interface, which is a COM interface. The
compiler reports an error for other COM interfaces, whose virtual table cannot
begin with the virtual table of the one base interface.
* The methods are in the virtual table in the order of their declarations. The
Microsoft C++ compiler places overloaded virtual functions of a C++ class in
another order, so an interface that native code declares with overloaded
methods does not match.
* A virtual table holds only the functions of its interface. It has no C++
run-time type information, so `dynamic_cast` and `typeid` do not work on a
reference to an object of a Slang class, and a tool that checks that
information on each call, such as the `vptr` check of
UndefinedBehaviorSanitizer, rejects the calls through such a reference.
`queryInterface` gives another interface of an object.
* The SHADER targets do not support COM interfaces, as they do not support
classes.

## Application Binary Interface

This section defines the ABI rules which code generated by the LLVM target
follows and expects of external code calling into it.

### Memory layout

The HOST targets share memory with C and C++ code, so the memory that their
code reaches through a pointer has the C layout by default, as it has on the
C++ based [CPU target](cpu-target.md): a vector is laid out as a struct of its
elements, structures are aligned and padded up to the largest alignment among
their fields, and booleans are a single byte. A `float3` occupies 12 bytes and
has the alignment of a `float`. Reflection reports the same layout: the type
layout that it gives by default for a struct has the offsets of the C struct.

The SHADER targets keep the layout of LLVM by default. It differs from the C
layout in the alignment of a vector, which is its size rounded up to the next
power of two: a `float3` is aligned to 16 bytes and occupies 16 bytes.

If you specify a different layout with flags like `-fvk-use-c-layout` or
`-fvk-use-scalar-layout`, all structure and array types on the stack and heap
will follow those layout rules. The memory behind a pointer whose type names a
layout, such as `LayoutPtr<T, CDataLayout>`, keeps that layout.

A field with an explicit offset, such as `[[vk::offset(8)]]`, is at that offset
in each of these layouts when the offset is a multiple of the alignment that
the type of the field has in the layout. Otherwise the field is at the next
multiple of that alignment: a `float3` field with `[[vk::offset(8)]]` is at
offset 8 in the C layout and at offset 16 in the layout of LLVM. The bytes that
the field leaves unused are padding. The C++ based CPU target does not apply
the attribute, so it lays such a struct out differently from the LLVM targets.

### Types and resources

* `StructuredBuffer` and `ByteAddressBuffer` are stored as `{ Type* data; intptr_t size; }`,
where `size` is the number of elements in `data`.

* Between Slang functions, vectors are passed as LLVM vector types. Native code sees a vector
as a struct of its elements; see [C calling convention](#c-calling-convention).

* Matrix types are lowered into arrays of vectors. Column and row major matrices are supported as normal.

### C calling convention

A function that native code defines or calls follows the C calling convention
of the target platform: a function declared `__extern_cpp`, `export` or
`[DllExport]`, other than a compute shader entry point, and a function that a
`[DllImport]` declaration loads from a library. The compiler gives such a function the
signature that a C compiler gives to the C function with the same parameters,
where each Slang type stands for this C type:

| Slang type                                       | C type                                               |
| ------------------------------------------------ | ---------------------------------------------------- |
| `bool`, integer and floating-point types         | the C type of the same size; `bool` is one byte      |
| `T*`, `Ptr<T>`, `NativeString`                   | a pointer                                            |
| enumeration                                      | its underlying integer type                          |
| `vector<T, N>`, such as `float3`                 | `struct { T x, y, z; }`, a struct of the N elements  |
| `matrix<T, R, C>`, such as `float3x4`            | `struct { vector<T, C> rows[R]; }`, a struct of rows |
| `struct`                                         | a struct with the same fields                        |
| `T[N]`                                           | `struct { T elements[N]; }`                          |
| `out`, `inout` and `__borrow` parameter of a `T` | a pointer to the C type of `T`                       |
| `ref` parameter of a `T`                         | a pointer to the C type of `T`, the argument itself  |

Consider these two functions:

```slang
struct Ray { float3 origin; float tMax; }

// Defined by native code and called from Slang.
__extern_cpp float intersect(Ray ray, float3 direction, out float3 hit);

// Defined in Slang and called by native code.
export __extern_cpp Ray makeRay(Ray base, float3 offset) { /* ... */ }
```

They have the following signatures in C:

```c
typedef struct { float x, y, z; } float3;
typedef struct { float3 origin; float tMax; } Ray;

float intersect(Ray ray, float3 direction, float3* hit);
Ray makeRay(const Ray* base, float3 offset);
```

A function that native code defines takes every parameter by value, as its
declaration says, and returns its result by value; it cannot return an array.
A function that the Slang module defines has the signature that the C++ based
CPU target gives to the same function: it takes a struct or an array parameter
by address and a vector or a matrix parameter by value, and it returns an array
through an additional pointer parameter at the end of the parameter list and
any other result by value. A `[DllExport]` function differs in one point, as it
does on the C++ based target: it takes a struct or an array parameter by value
(see [Exported functions](#exported-functions)).

The compiler implements the convention of these platforms. How a struct, a
vector, a matrix or an array is passed depends on its size and its fields:

| Platform                                | An aggregate that is passed by value                                                                                                                                                          |
| --------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| x86-64 Linux and macOS (System V)       | At most 16 bytes: in up to two registers, a general-purpose one for each 8 bytes that hold an integer and a vector one for 8 bytes of floating-point values. Larger, or when the registers that are left do not hold all of it: copied to the stack. A larger result is written through a hidden pointer. |
| x86-64 Windows                          | 1, 2, 4 or 8 bytes: as an integer of that size. Otherwise the caller passes the address of a copy that is aligned to 16 bytes, and a result is written through a hidden pointer.               |
| AArch64 Linux, macOS and Windows        | One to four floating-point values of one type: in as many vector registers. Otherwise at most 16 bytes: in up to two general-purpose registers. Larger: the caller passes the address of a copy, and a result is written through a hidden pointer. |

A `bool` and an integer narrower than `int` are extended to 32 bits where the
convention requires it: by the caller on x86-64 Linux and macOS and on AArch64
macOS, and only a `bool` on x86-64 Windows.

For any other target, such as 32-bit x86, the compiler reports an error for a
function at this boundary that passes an aggregate by value, a `bool` or an
integer narrower than `int`. A function whose parameters and result are
pointers, floating-point values and integers of at least 32 bits compiles for
every target.

Values cross the boundary in the C layout. Where the layout of the target
differs from it, on a SHADER target or with one of the layout flags above, the
generated code converts each value that is passed or returned by value, and
each `out`, `inout` and `__borrow` parameter, between the two layouts. A `ref`
parameter is the address of the argument itself, which a converted copy cannot
stand for, so the compiler reports an error for a function at this boundary
that has a `ref` parameter of a type whose two layouts differ. The memory
behind a pointer (`T*`) is not converted: native code that shares memory with
the code of a SHADER target through a pointer sees the layout of that target.
A struct that has a field with an explicit offset crosses the boundary with
the size, the alignment and the field offsets of its C layout, and the
convention treats the bytes that no field occupies as padding.

The following values have no C representation that the compiler can pass, and
it reports an error for a function at this boundary that passes one by value:

* a vector of `bool`,
* a struct, a vector, a matrix or an array that holds a `half`,
* a type without a fixed size.

A vector of `bool` cannot cross the boundary in memory either: LLVM generated
code does not keep one in memory as C does, with one byte for each element, and
a store of the whole vector writes packed bits. The compiler also reports a
function at this boundary that has an `out`, `inout`, `__borrow` or `ref`
parameter of such a vector, or of a struct or an array that holds one, and a
function of the Slang module that takes such a struct or array by address. It
does not report a pointer (`T*`) to such a vector, and native code cannot read
the memory behind one as an array of `bool`.

The Microsoft C++ compiler returns a class that has a constructor through a
hidden pointer, also where it returns a plain struct of the same size in a
register. The `Vector` and `Matrix` types of the Slang C++ prelude have
constructors, so on Windows, C++ code declares a function that returns a vector
or a matrix to or from LLVM generated code with a plain struct, as in the
example above, and not with the prelude types.

### C foreign functions

A Slang module calls a C function after declaring it with `__extern_cpp`:

```slang
__extern_cpp double hypot(double x, double y);
```

The linker resolves the function when the object code is linked, and JIT
compiled code finds it among the symbols of the process.

On the HOST targets, a module also calls a function of a shared library that
the program loads at run time, after declaring it with `[DllImport]`:

```slang
struct Size { float width; float height; }

[DllImport("shapes", "shapes_area")]
float area(Size size);

[DllImport("shapes", "shapes_find")]
bool find(String name, out Size size);
```

The first call of `area` loads the library `shapes`, finds the function
`shapes_area` in it and keeps its address, and every call calls the function
through that address. The generated code calls `slang-rt` to load the library
and to find the function, so the image depends on `slang-rt`. `slang-rt` names
the file as the platform does, `shapes.dll` on Windows, `libshapes.so` on Linux
and `libshapes.dylib` on macOS, and the platform searches for it as for any
library that a program loads by name. An import whose library name is empty
finds the function among the functions that the program itself exports. When
the library or the function is missing, the program reports it and ends.

The imported function follows the [C calling convention](#c-calling-convention)
as a function that native code defines does, so the two functions above have
these signatures in C:

```c
typedef struct { float width; float height; } Size;

float shapes_area(Size size);
bool shapes_find(const char* name, Size* size);
```

A shared library that the C++ based target of Slang builds returns a vector or
a matrix as the `Vector` or `Matrix` class of the C++ prelude. On Windows, an
import therefore cannot receive a vector or a matrix that such a library
returns by value, as the C calling convention above explains for the Microsoft
C++ compiler. A vector or a matrix that the import passes as a parameter is not
affected.

The signature of an import accepts the same types as on the C++ based target.
Besides the types in the table of the C calling convention:

* A `String` parameter is passed as a `const char*` that points to the bytes of
the string, which end with a zero byte. The pointer is valid until the function
returns. An import cannot return a `String`, or take one through an `out` or
`inout` parameter.
* A `Tuple` is passed as a struct of its elements.

### Exported functions

On the HOST targets, a module defines a function that native code finds by its
name at run time with `[DllExport]`:

```slang
struct Size { float width; float height; }

[DllExport]
float shapes_area(Size size) { return size.width * size.height; }

[DllExport]
bool shapes_find(String name, out Size size) { /* ... */ }
```

The image that the code of the module becomes a part of exports the function
under its name. The image can be a shared library, and it can be an executable:
a library that the executable loads finds the function there, and so does an
import of the executable itself whose library name is empty.

The exported name is the name of the declaration alone, without its parameter
types or the namespace around it. Two `[DllExport]` functions with the same
name, such as two overloads, are an error.

* On Windows, the function is in the export table of the image, which lists
only the `[DllExport]` functions.
* On Linux and macOS, the function is among the dynamic symbols of the image.
An executable has them because Slang links it with `-rdynamic`, with which it
exports every function that is visible outside the module.

The exported function follows the [C calling convention](#c-calling-convention),
and it takes each parameter as its declaration says: a struct or an array by
value, where a function that is only marked `export` takes its address. The two
functions above have these signatures in C:

```c
typedef struct { float width; float height; } Size;

float shapes_area(Size size);
bool shapes_find(const char* name, Size* size);
```

The signature of an export accepts the same types as the signature of an
import. Besides the types in the table of the C calling convention:

* A `String` parameter is a `const char*` that points to bytes that end with a
zero byte. The generated code makes a string with a copy of these bytes before
it calls the function, and releases its reference to the string when the
function has returned. The bytes stay with the caller. An export cannot return
a `String`, or take one through an `out` or `inout` parameter; it returns a
`NativeString`, a pointer to bytes that have to outlive the call.
* A `Tuple` is passed as a struct of its elements.
* An array result is written through an additional pointer parameter at the end
of the parameter list, as for a function that is marked `export`.

A program that the C++ based target of Slang builds declares a vector or a
matrix that an import returns as the `Vector` or `Matrix` class of the C++
prelude. On Windows, such a program therefore cannot receive a vector or a
matrix that an exported function returns by value, as the C calling convention
above explains for the Microsoft C++ compiler. C or C++ code that declares the
result as a plain struct is not affected.

## Limitations

The LLVM target support is work-in-progress, and there are currently many
limitations.

### CPU targets only

Currently, support is limited to conventional CPU targets. The emitted LLVM IR
is not compatible with LLVMs SPIR-V target, for example. At least resource
bindings and pointer address spaces would have to be accounted for to expand
support to GPU targets. Slang already has native emitters for GPU targets, so
you can use those instead of going through LLVM.

### Missing compute shader features

* No `groupshared`
* No barriers.
* No atomics.
* No wave operations.

These limitations stem from the fact that work items / threads of a work group
are currently run serially instead of actually being in parallel. This may be
improved upon later.

### Limited vectorization

Vector instructions are vectorized in the way typical CPU math libraries
(e.g. GLM) vectorize, as long as the target CPU allows for vector instructions.
This is worse than how GPUs do it, where each work item / thread gets a SIMD
lane. This aspect may be improved upon later.

### Missing types

* No texture or sampler types.
* No acceleration structures.

These are missing due to limitation of scope for the initial implementation,
and may be added later.

### Code that is written for the C++ backend

A Slang module can hold C++ text for the C++ based [CPU target](cpu-target.md).
The LLVM targets cannot use that text:

* A function whose only definition is an intrinsic for C++ has no definition
in the LLVM module:

  ```slang
  __target_intrinsic(cpp, "(($0) + 1)")
  int addOne(int value);
  ```

  The module declares `addOne`, and the link reports it as an undefined symbol.
  Give such a function a body in Slang, or an intrinsic for LLVM whose text is
  LLVM IR, such as `__target_intrinsic(llvm, "%result = add $0, 1")`, where
  `$0` stands for the first argument with its type.
* In a function body, the text of an `__intrinsic_asm` is LLVM IR on these
targets. A body that holds C++ text needs a `__target_switch` with a
`case cpp:` for that text and a `case llvm:` for these targets.
* `__requirePrelude`, which adds C++ text to the generated source file, is not
supported. The compiler stops with an internal error for it.

### Platforms of executables and shared libraries

* The `exe` and `sharedlib` targets build an image for the machine that runs
the Slang compiler. For another platform, generate object code with
`-llvm-target-triple` and link it with the tools of that platform.
* The [C calling convention](#c-calling-convention) is implemented for x86-64
and AArch64. 32-bit x86 Windows is not a usable target: `slang-rt` defines its
functions with the `__stdcall` convention there, and the generated code calls
them with the C convention.
* The export of global variables from an image is not supported (see
[Executables and shared libraries](#executables-and-shared-libraries)).
* The first call of a `[DllImport]` function is not synchronized, as on the C++
based target: two threads that call imports for the first time at the same
moment race.

## Gotchas

### Inline LLVM IR is checked only on request

The compiler runs the LLVM verifier on the module that it generates. It stops
with an error for a module that the verifier rejects only with
`-validate-with-downstream-compiler`. Without the option, it prints the message
of the verifier and goes on, so a mistake in inline LLVM IR can produce an
image that does not work.

### Out-of-bounds buffer access

Attempting to index past the end of any buffer type is undefined behaviour. It
is not guaranteed to return zero as in HLSL; segmentation faults and memory
corruption are more than likely to occur!
