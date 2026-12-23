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
backends. The fields of the class follow the header. They are laid out by the
rules of the [Application Binary Interface](#application-binary-interface)
below, so the offset of a field can differ from the C++ based target: a `float`
field behind a `float3` field is 16 bytes behind it here, and 12 bytes there.

The generated code counts references inline. It calls `slang-rt` to allocate,
destroy and free an instance, so an image that uses a class depends on
`slang-rt` on every platform.

An instance has to be destroyed by code of the backend that created it. The
code that gives up the last reference destroys and frees the instance with the
functions of its own backend: those of `slang-rt` here, and `new` and `delete`
on the C++ based target. A reference to an instance therefore must not pass
between an image of this target and an image of the C++ based target.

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
layout that the backend gives the element type (see
[Application Binary Interface](#application-binary-interface)), so an array of
bytes has the same layout on both backends, and an array of `float3` does not.

A `String` is a reference to an array object that holds the bytes of the
string and a zero byte behind them, and the empty string is the null reference.
The SHADER targets have no objects, so a `String` is a `NativeString` there:
the pointer to the bytes of a string literal.

## Application Binary Interface

This section defines the ABI rules which code generated by the LLVM target
follows and expects of external code calling into it.

The default type layout aligns vectors to the next power of two, structures are
aligned and padded up to the largest alignment among their fields, and booleans
are a single byte.

If you specify a different layout with flags like `-fvk-use-c-layout` or
`-fvk-use-scalar-layout`, all structure and array types on the stack and heap
will follow those layout rules.

### Types and resources

* `StructuredBuffer` and `ByteAddressBuffer` are stored as `{ Type* data; intptr_t size; }`,
where `size` is the number of elements in `data`.

* Vectors are passed as LLVM vector types; there's no direct equivalent in standard C or C++.

* Matrix types are lowered into arrays of vectors. Column and row major matrices are supported as normal.

### Aggregate parameters

All aggregates (structs and arrays) are always passed by reference in Slang's
LLVM emitter. Other than that, the target platform's C calling conventions are
followed. This stems from [LLVM not handling aggregates correctly](https://discourse.llvm.org/t/passing-structs-to-c-functions/83938/8) in calling conventions, and requiring every frontend to painstakingly
reimplement the same per-target logic if they want full C compatibility.

This means that if you declare a function like this in Slang:
```slang
export __extern_cpp MyStruct func(MyStruct val);
```

It would have the following signature in C:
```slang
void func(const MyStruct *val, MyStruct *returnval);
```

In other words, aggregate parameters are turned into pointers and aggregate
return values are turned into an additional pointer-typed parameter at the end
of the parameter list.

### C foreign functions

Due to the aggregate parameter passing limitation of LLVM, calling arbitrary C
functions from Slang is complicated, and a hypothetical binding generator would
need to generate calling convention adapter functions. A binding generator would
be a useful tool to include, but remains as future work.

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

### Compatibility with prior CPU Slang features

There are limitations regarding features of the existing C++ based [CPU target](./cpu-target.md).
The following features are not yet supported:

* COM interfaces.
* `[DllImport]` functions, and with them the conversion of a `String` into the
pointer to characters that native code takes.

The implementation of COM interfaces relies on C++ features, and is not trivial
to implement in LLVM. Support for them may be added later. Until then, a
function that the module imports from native code takes and returns a
`NativeString` where it exchanges a string.

### Missing types

* No texture or sampler types.
* No acceleration structures.

These are missing due to limitation of scope for the initial implementation,
and may be added later.

## Gotchas

### Out-of-bounds buffer access

Attempting to index past the end of any buffer type is undefined behaviour. It
is not guaranteed to return zero as in HLSL; segmentation faults and memory
corruption are more than likely to occur!
