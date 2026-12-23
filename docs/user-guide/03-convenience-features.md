---
layout: user-guide
permalink: /user-guide/convenience-features
---

# Basic Convenience Features

This topic covers a series of nice-to-have language features in Slang. These features are not supported by HLSL but are introduced to Slang to simplify code development. Many of these features are added to Slang per request of our users.

## Type Inference in Variable Definitions

Slang supports automatic variable type inference:

```slang
var a = 1; // OK, `a` is an `int`.
var b = float3(0, 1, 2); // OK, `b` is a `float3`.
```

Automatic type inference requires an initialization expression to be present. Without an initial value, the compiler is not able to infer the type of the variable. The following code will result in a compiler error:

```slang
var a; // Error, cannot infer the type of `a`.
```

You may use the `var` keyword to define a variable in a modern syntax:

```slang
var a : int = 1; // OK.
var b : int; // OK.
```

## Immutable Values

The `var` syntax and the traditional C-style variable definition introduce a _mutable_ variable whose value can be changed after its definition. If you wish to introduce an immutable or constant value, you may use the `let` keyword:

```slang
let a = 5; // OK, `a` is `int`.
let b : int = 5; // OK.
```

Attempting to change an immutable value will result in a compiler error:

```slang
let a = 5;
a = 6; // Error, `a` is immutable.
```

## Compile-Time Constants (`constexpr`)

The Slang language allows `constexpr` to be used as a modifier, but at present it is not fully implemented and will not behave as users familiar with `constexpr` in C++ might expect. Use of `constexpr` in Slang code is currently discouraged.

Slang does not evaluate user-defined function bodies at compile time, so `constexpr` will parse but does not cause an expression to be evaluated at compile time. Depending on where the modifier appears, Slang currently reacts as follows:

- On a **variable or global**, `constexpr` is treated as `const`, and Slang emits `warning 31227`. Use `static const` for a global constant instead.
- On a **function or other callable declaration** (a method, initializer, subscript, accessor, or operator), `constexpr` is ignored, and Slang emits `warning 31228`.

These warnings may be turned into errors in a future version of the Slang language.

When you need a value that is guaranteed to be known at compile time, use a literal, a `static const` initialized from a compile-time constant, a preprocessor `#define`, or a generic value parameter (`struct Foo<int N> { ... }`).

## Namespaces

You can use the `namespace` syntax to define symbols in a namespace:

```slang
namespace ns
{
    int f();
}
```

Slang also supports the abbreviated syntax for defining nested namespaces:

```slang
namespace ns1.ns2
{
    int f();
}
// equivalent to:
namespace ns1::ns2
{
    int f();
}
// equivalent to:
namespace ns1
{
    namespace ns2
    {
        int f();
    }
}
```

To access symbols defined in a namespace, you can use their qualified name with namespace prefixes:

```slang
void test()
{
    ns1.ns2.f();
    ns1::ns2::f(); // equivalent syntax.
}
```

Symbols defined in the same namespace can access each other without a qualified name. This is true even if the referenced symbol is defined in a different file or module:

```slang
namespace ns
{
    int f();
    int g() { f(); } // OK.
}
```

You can also use the `using` keyword to pull symbols defined in a different namespace to
the current scope, removing the requirement for using fully qualified names.

```slang
namespace ns1.ns2
{
    int f();
}

using ns1.ns2;
// or:
using namespace ns1.ns2; // alternative syntax.

void test() { f(); } // OK.
```

## Member functions

Slang supports defining member functions in `struct`s. For example, it is allowed to write:

```slang
struct Foo
{
    int compute(int a, int b)
    {
        return a + b;
    }
}
```

You can use the `.` syntax to invoke member functions:

```slang
Foo foo;
int rs = foo.compute(1,2);
```

Slang also supports static member functions. For example:

```slang
struct Foo
{
    static int staticMethod(int a, int b)
    {
        return a + b;
    }
}
```

Static member functions are accessed the same way as other static members, via either the type name or an instance of the type:

```slang
int rs = Foo.staticMethod(a, b);
```

or

```slang
Foo foo;
...
int rs = foo.staticMethod(a,b);
```

### Mutability of member functions

For GPU performance considerations, the `this` argument in a member function is immutable by default. Attempting to modify `this` will result in a compile error. If you intend to define a member function that mutates the object, use `[mutating]` attribute on the member function as shown in the following example.

```slang
struct Foo
{
    int count;

    [mutating]
    void setCount(int x) { count = x; }

    // This would fail to compile.
    // void setCount2(int x) { count = x; }
}

void test()
{
    Foo f;
    f.setCount(1); // Compiles
}
```

## Properties

Properties provide a convenient way to access values exposed by a type, where the logic behind accessing the value is defined in `getter` and `setter` function pairs. Slang's `property` feature is similar to C# and Swift.

```slang
struct MyType
{
    uint flag;

    property uint highBits
    {
        get { return flag >> 16; }
        set { flag = (flag & 0xFF) + (newValue << 16); }
    }
};
```

Or equivalently in a "modern" syntax:

```slang
struct MyType
{
    uint flag;

    property highBits : uint
    {
        get { return flag >> 16; }
        set { flag = (flag & 0xFF) + (newValue << 16); }
    }
};
```

You may also use an explicit parameter for the setter method:

```slang
property uint highBits
{
    set(uint x) { flag = (flag & 0xFF) + (x << 16); }
}
```

> #### Note
>
> Slang currently does not support automatically synthesized `getter` and `setter` methods. For example,
> the following code is not supported:
>
> ```
> property uint highBits {get;set;} // Not supported yet.
> ```

## Initializers

### Constructors

> #### Note
>
> The syntax for defining constructors is subject to future change.

Slang supports defining constructors in `struct` types. You can write:

```slang
struct MyType
{
    int myVal;
    __init(int a, int b)
    {
        myVal = a + b;
    }
}
```

You can use a constructor to construct a new instance by using the type name in a function call expression:

```slang
MyType instance = MyType(1,2);  // instance.myVal is 3.
```

You may also use a C++-style initializer list to invoke a constructor:

```slang
MyType instance = {1, 2};
```

If a constructor does not define any parameters, it will be recognized as a _default_ constructor that will be automatically called at the definition of a variable:

```slang
struct MyType
{
    int myVal;
    __init()
    {
        myVal = 10;
    }
};

int test()
{
    MyType test;
    return test.myVal; // returns 10.
}
```

**Slang 2025 and previous language versions only:** Slang will also implicitly call a _default_ constructor of
all parents of a derived struct (but see caveats):

```slang
struct MyType_Base
{
    int myVal1;

    __init()
    {
        myVal1 = 22;
    }
}

struct MyType1 : MyType_Base
{
    int myVal2;

    __init()
    {
        // implicitly calls `MyType_Base::__init()`
        myVal2 = 15;
    }
}

void testMyType1()
{
    MyType1 a;
    // a.myVal1 == 22
    // a.myVal2 == 15
}

struct MyType2 : MyType_Base
{
    // Caveat!
    //
    // This struct does not have a user-defined constructor. No
    // constructor is generated, since the base has a user-defined
    // constructor.
    //
    // See also https://github.com/shader-slang/slang/issues/13064
}

void testMyType2()
{
    MyType2 b1; // uninitialized

    // will not compile
    MyType2 b2 = { };
}
```

> ⚠️ **Warning:** Struct-from-struct inheritance is unstable in Slang 2025 and earlier language versions, and
> has been removed in Slang 2026. Use composition (a struct as a member) instead. In those earlier versions, a
> struct that inherits from another struct also cannot be used as an entry-point varying input or output when
> targeting SPIR-V or GLSL, or as a varying input when targeting Metal or WGSL.

### Member Init Expressions

Slang supports member init expressions:

```slang
struct MyType
{
    int myVal = 5;
}
```

## Operator Overloading

Slang allows defining operator overloads as global methods:

```slang
struct MyType
{
    int val;
    __init(int x) { val = x; }
}

MyType operator+(MyType a, MyType b)
{
    return MyType(a.val + b.val);
}

int test()
{
    MyType rs = MyType(1) + MyType(2);
    return rs.val; // returns 3.
}
```

Slang currently supports overloading the following operators: `+`, `-`, `*`, `/`, `%`, `&`, `|`, `<`, `>`, `<=`, `>=`, `==`, `!=`, unary `+`, unary `-`, `~`, and `!`. Please note that overloading the `&&` and `||` operators is not supported.

In addition, you can overload operator `()` as a member method:

```slang
struct MyFunctor
{
    int operator()(float v)
    {
        // ...
    }
}
void test()
{
    MyFunctor f;
    int x = f(1.0f); // calls MyFunctor::operator().
    int y = f.operator()(1.0f); // explicitly calling operator().
}
```

## Subscript Operator

Slang allows overriding `operator[]` with `__subscript` syntax:

```slang
struct MyType
{
    int val[12];
    __subscript(int x, int y) -> int
    {
        get { return val[x*3 + y]; }
        set { val[x*3+y] = newValue; }
    }
}
int test()
{
    MyType rs;
    rs[0, 0] = 1;
    rs[1, 0] = rs[0, 0] + 1;
    return rs[1, 0]; // returns 2.
}
```

## Tuple Types

Tuple types can hold a collection of values of different types.
Tuple types are defined in Slang with the `Tuple<...>` syntax, and
constructed with either a constructor or the `makeTuple` function:

```slang
Tuple<int, float, bool> t0 = Tuple<int, float, bool>(5, 2.0f, false);
Tuple<int, float, bool> t1 = makeTuple(3, 1.0f, true);
```

Tuple elements can be accessed with `_0`, `_1` member names:

```slang
int i = t0._0; // 5
bool b = t1._2; // true
```

You can use the swizzle syntax similar to vectors and matrices to form new
tuples:

```slang
t0._0_0_1 // evaluates to (5, 5, 2.0f)
```

You can concatenate two tuples:

```slang
concat(t0, t1) // evaluates to (5, 2.0f, false, 3, 1.0f, true)
```

If all element types of a tuple conform to `IComparable`, then the tuple itself
will conform to `IComparable`, and you can use comparison operators on the tuples
to compare them:

```slang
let cmp = t0 < t1; // false
```

You can use `countof()` on a tuple type or a tuple value to obtain the number of
elements in a tuple. This is considered a compile-time constant.

```slang
int n = countof(Tuple<int, float>); // 2
int n1 = countof(makeTuple(1,2,3)); // 3
```

All tuple types will be translated to `struct` types, and receive the same layout
as `struct` types.

## `Optional<T>` type

Slang supports the `Optional<T>` type to represent a value that may not exist.
The dedicated `none` value can be used for any `Optional<T>` to represent no value.
`Optional<T>::value` property can be used to retrieve the value.

```slang
struct MyType
{
    int val;
}

int useVal(Optional<MyType> p)
{
    if (p == none)        // Equivalent to `!p.hasValue`
        return 0;
    return p.value.val;
}

int caller()
{
    MyType v;
    v.val = 0;
    useVal(v);  // OK to pass `MyType` to `Optional<MyType>`.
    useVal(none);  // OK to pass `none` to `Optional<MyType>`.
    return 0;
}
```

## `Conditional<T, bool condition>` Type

A `Conditional` type can be used to define struct fields that can be specialized away. If `condition` is `false`, the field will be removed
by the compiler from the target code. This is useful for scenarios where a developer would like to make sure a field is not defined in a
specialized shader variant when it is not used by the shader.

For example, a common use case is to define the vertex shader output / fragment shader input:

```slang
interface IVertex
{
    property float3 position{get;}
    property Optional<float3> normal{get;}
    property Optional<float3> color{get;}
}

struct Vertex<bool hasNormal, bool hasColor> : IVertex
{
    private float3 m_position;
    private Conditional<float3, hasNormal> m_normal;
    private Conditional<float3, hasColor> m_color;

    __init(float3 position, float3 normal, float3 color)
    {
        m_position = position;
        m_normal = normal;
        m_color = color;
    }

    property float3 position
    {
        get { return m_position; }
    }
    property Optional<float3> normal
    {
        get { return m_normal; }
    }
    property Optional<float3> color
    {
        get { return m_color; }
    }
}
```

In this example, `Vertex` type is parameterized on `hasNormal` and `hasColor`. If `hasNormal` is false, the `m_normal` field will be eliminated in the target code, allowing a specialized vertex shader to declare minimum output fields. For example, a vertex shader
can be defined as follows:

```slang
[shader("vertex")]
Vertex<hasNormal, hasColor> vertMain<bool hasNormal, bool hasColor>(VertexIn inputVertex)
{
    ...
}
```

## `if_let` syntax

Slang supports the `if (let name = expr)` syntax to simplify the code when working with `Optional<T>` or `Conditional<T, hasValue>` value. The syntax is similar to Rust's
`if let` syntax, the value expression must be an `Optional<T>` or `Conditional<T, hasValue>` type, for example:

```slang
Optional<int> getOptInt() { ... }

void test()
{
    if (let x = getOptInt())
    {
        // if we are here, `getOptInt` returns a value `int`.
        // and `x` represents the `int` value.
    }
}
```

## `for`-`in` loops

Slang supports the `for (name in sequence)` syntax to visit the elements of a sequence one at a time. The loop
is part of Slang 202c, which a program selects with the `-std 202c` option or with `#language slang 202c`. The
loop declares `name` as an immutable variable that holds a copy of the current element, for example:

```slang
int sum(int values[4])
{
    int result = 0;
    for (x in values)
        result += x;
    return result;
}
```

The loop takes the name of its variable alone, so it cannot be written with `let` or `var` in front of the name.
The variable is immutable, and an assignment to it would not change the element in the sequence.

`break` and `continue` work as in any other loop. The sequence can be an array, or a value of any type that
conforms to the `IEnumerable<T>` interface, where `T` is the type of the elements. A sequence hands out its
elements through a cursor, which is a value that records how far the loop has come. A type conforms by providing
a type `Cursor`, a `makeCursor` method, which returns a cursor at the first element, and a `readAndMoveNext`
method, which returns the element at a cursor and moves the cursor to the next element, or returns `none` after
the last one:

```slang
// The integers from `first` up to, but not including, `end`.
struct IntRange : IEnumerable<int>
{
    int first;
    int end;

    // A cursor is the next integer that the range hands out.
    typealias Cursor = int;

    Cursor makeCursor() { return first; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor >= end)
            return none;
        cursor++;
        return cursor - 1;
    }
}

int sumOfRange()
{
    int result = 0;
    for (i in IntRange(0, 4))
        result += i; // 0 + 1 + 2 + 3
    return result;
}
```

The loop requires the conformance. A type that has methods named `makeCursor` and `readAndMoveNext` and does not
conform to `IEnumerable<T>` cannot be used as the sequence of a loop, and neither can a type that conforms to
`IEnumerable<T>` for more than one type `T`, because the loop would have no single element type. The conformance
is that of the type of `sequence` itself: the loop does not dereference a pointer as a member reference does, so
a pointer to a sequence is not a sequence, and `for (x in *pointer)` visits the sequence that `pointer` points to.

The loop `for (x in sequence) body` is shorthand for the following code, in which `cursor` stands for a variable
that the program cannot name and the two calls go to the methods that satisfy the requirements of
`IEnumerable<T>`, except that the loop evaluates `sequence` only once, before the first iteration:

```slang
for (var cursor = sequence.makeCursor();;)
{
    if (let x = sequence.readAndMoveNext(cursor))
        body
    else
        break;
}
```

The sequence keeps the elements, so a loop over an array does not copy the array. In return, a loop reads its
sequence until the loop ends, and nothing may write to the sequence meanwhile: the body must not assign to the
sequence or to one of its elements, and it must not add an element or remove one. The behavior of a loop whose
sequence is written to is undefined.

A generic function can accept any sequence by using `IEnumerable<T>` as a constraint:

```slang
int sum<S : IEnumerable<int>>(S sequence)
{
    int result = 0;
    for (x in sequence)
        result += x;
    return result;
}
```

## `reinterpret<T>` operation

Sometimes it is useful to reinterpret the bits of one type as another type, for example:

```slang
struct MyType
{
    int a;
    float2 b;
    uint c;
}

MyType myVal;
float4 myPackedVector = packMyTypeToFloat4(myVal);
```

The `packMyTypeToFloat4` function is usually implemented by bit casting each field in the source type and assigning it into the corresponding field in the target type,
by calling `intAsFloat`, `floatAsInt` and using bit operations to shift things in the right place.
Instead of writing `packMyTypeToFloat4` function yourself, you can use Slang's built-in `reinterpret<T>` to do just that for you:

```slang
float4 myPackedVector = reinterpret<float4>(myVal);
```

`reinterpret` can pack any type into any other type as long as the target type is no smaller than the source type.

## Pointers (limited)

Slang supports pointers when generating code for SPIR-V, C++, and CUDA targets. The syntax for pointers is similar to C, with the exception that operator `.` can also be used to dereference a member from a pointer. For example:

```slang
struct MyType
{
    int a;
};

int test(MyType* pObj)
{
    MyType* pNext = pObj + 1;
    MyType* pNext2 = &pNext[1];
    return pNext.a + pNext->a + (*pNext2).a + pNext2[0].a;
}

cbuffer Constants
{
    MyType *ptr;
};

int validTest()
{
    return test(ptr);
}

int invalidTest()
{
    // cannot produce a pointer from a local variable
    MyType obj;
    return test(&obj); // !! ERROR !!
}
```

Pointer types can also be specified using the generic syntax
`Ptr<MyType, AccessMode=Access.ReadWrite, AddressSpace=AddressSpace.Device>`. The generic syntax allows
declaring pointers to read-only and immutable values, and pointers to address spaces other than
`Device`. Pointers to immutable values can also be declared with type alias
`ImmutablePtr<T, AddressSpace>`. `Ptr<MyType>` is equivalent to `MyType*`.

### Limitations

- Slang supports pointers to global and shared memory but not local memory. It is invalid to define a pointer to a local variable.

- Slang supports pointers that are defined as shader parameters (e.g. as a constant buffer field).

- Slang can produce pointers using the & operator from data in global memory.

- Slang doesn't support forming pointers to opaque handle types, e.g. `Texture2D`. For handle pointers, use `DescriptorHandle<T>` instead.

- Slang doesn't support custom alignment specification. Functions
  `loadAligned()` and `storeAligned()` may be used for loads and stores using pointers with known alignment.

- Slang currently does not support `const` pointers.

## `DescriptorHandle` for Bindless Descriptor Access

Slang supports the `DescriptorHandle<T>` type that represents a bindless handle to a resource. This feature provides a portable way of implementing
the bindless resource idiom. When targeting HLSL, GLSL, and SPIR-V, where descriptor types (e.g., textures, samplers, and buffers) are opaque handles,
`DescriptorHandle<T>` will translate into a `uint2` so it can be defined in any memory location. The underlying `uint2` value is treated as an index
to access the global descriptor heap or resource array in order to obtain the actual resource handle. On targets where resource handles
are not opaque handles, `DescriptorHandle<T>` maps to `T` and will have the same size and alignment defined by the target.

`DescriptorHandle<T>` is declared as:

```slang
struct DescriptorHandle<T> where T:IOpaqueDescriptor {}
```

where `IOpaqueDescriptor` is an interface implemented by all resource types, including textures,
`ConstantBuffer`, `RaytracingAccelerationStructure`, `SamplerState`, `SamplerComparisonState` and all types of `StructuredBuffer`.

You may also write `Texture2D.Handle` as a shorthand for `DescriptorHandle<Texture2D>`.

`DescriptorHandle<T>` can implicitly convert to `T`, for example:

```slang
uniform StructuredBuffer<DescriptorHandle<Texture2D>> textures;
uniform int textureIndex;

// define a descriptor handle using builtin convenience typealias:
uniform StructuredBuffer<float4>.Handle output;

[numthreads(1,1,1)]
void main()
{
    output[0] = textures[textureIndex].Load(int3(0));

    // Alternatively, this syntax is also valid:
    (*output)[0] = textures[textureIndex].Load(int3(0));
}
```

### Direct Descriptor-Heap Indexing

For source compatibility with HLSL Shader Model 6.6, Slang also accepts `ResourceDescriptorHeap[index]`
and `SamplerDescriptorHeap[index]` directly as _input_ syntax. Indexing either heap yields an untyped
handle whose concrete type is recovered from the assignment target, so you can write:

```slang
[numthreads(1,1,1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    // Recover the resource/sampler type from the declared variable type:
    Texture2D    t = ResourceDescriptorHeap[tid.x];
    SamplerState s = SamplerDescriptorHeap[tid.y];

    // Or recover a `DescriptorHandle<T>` (equivalently `T.Handle`):
    Texture2D.Handle th = ResourceDescriptorHeap[tid.x];
}
```

`ResourceDescriptorHeap` only converts to resource (CBV/SRV/UAV) types and `SamplerDescriptorHeap` only
to sampler types; a heap-family mismatch (for example `SamplerState s = ResourceDescriptorHeap[i];`, or
`Texture2D.Handle th = SamplerDescriptorHeap[j];`) is a compile error. Separately, a combined
texture-sampler (e.g. `Sampler2D`) needs two distinct heap indices -- one for the texture and one for
the sampler -- on HLSL and on SPIR-V with the `spvDescriptorHeapEXT` extension, whose lowering keeps
the two as separate descriptors. A single-index `ResourceDescriptorHeap[i]` handle supplies only one,
so building a combined sampler from it is a compile-time error on those targets; use the explicit
`Sampler2D.Handle(uint2(resourceIndex, samplerIndex))` form, which supplies both, instead. The
single-index form is accepted on the default SPIR-V and GLSL model, where a combined sampler is a
single native descriptor read by one heap index. (On WGSL, recovering a combined texture-sampler from
the descriptor heap is not currently supported in either form -- an unrelated limitation of WGSL's
combined-sampler lowering.) The recovered value rides the
existing `DescriptorHandle<T>` lowering, so this syntax is available on the same targets as the
`DescriptorHandle<T>` representation it builds — HLSL, SPIR-V, GLSL, and WGSL — and lowers through the
bindless path described below. On targets where that representation is unavailable (Metal, CUDA, CPU),
using the syntax is diagnosed at compile time, exactly as explicit `DescriptorHandle<T>` construction is.

Under `spvBindlessTextureNV`, a texture/sampler `.Handle` is a native `uint64` bindless handle that
cannot hold a `uint2` heap index, so recovering a `T.Handle` from a heap index is **rejected at compile
time**. The supported way to index the heap for such a type is to enable `spvDescriptorHeapEXT` and
recover the resource type `T` directly (`Texture2D t = ResourceDescriptorHeap[i];`), which loads the
descriptor from the EXT heap. Under `spvBindlessTextureNV` **without** `spvDescriptorHeapEXT` there is no
heap to load from: recovering the `T.Handle` is likewise rejected, and recovering the resource type `T`
directly is **not** diagnosed but currently produces incorrect code (the index is reinterpreted as a
native handle) — avoid it until this direct-resource path is diagnosed too (tracked as follow-up work).

By default, when targeting HLSL, `DescriptorHandle<T>` translates to uses of `ResourceDescriptorHeap[index]` and `SamplerDescriptorHeap[index]`.
In particular, when combined with combined texture sampler types (e.g. `Sampler2D`), Slang will fetch the texture using the first
component of the handle, and the sampler state from the second component of the handle. For example:

```slang
uniform DescriptorHandle<Sampler2D> s;
void test()
{
    s.Sample(uv);
}
```

translates to:

```hlsl
uniform uint2 s;
void test()
{
    Texture2D(ResourceDescriptorHeap[s.x]).Sample(
        SamplerState(SamplerDescriptorHeap[s.y]),
        uv
    );
}
```

When targeting SPIR-V, Slang can generate two flavors of code for descriptor handles depending on whether
the `spvDescriptorHeapEXT` capability is declared or requested on the compilation request.

### Default Slang Behavior

Without requesting `spvDescriptorHeapEXT`, Slang introduces a global array of descriptors and fetches
from it. The descriptor set ID of the global descriptor array can be configured with the
`-bindless-space-index` (or `CompilerOptionName::BindlessSpaceIndex` when using the API) option.

Reflection reports this value as a reserved bindless space for descriptor-handle-capable targets.
That reservation can be present even when optimization and target lowering remove all descriptor
handle uses from the emitted shader. Hosts that need to decide whether to bind a descriptor heap
should query target metadata for `IBindlessResourceMetadata::usesBindlessResourceHeap()` instead of
using `getBindlessSpaceIndex() >= 0` as the usage test.

Default behavior calls `defaultGetDescriptorFromHandle` with its default
`BindlessDescriptorOptions.VkMutable` preset. That preset uses the
`VkMutableBindlessBindings` enum to assign binding indices based on descriptor types:

| Enum Value              | Vulkan Descriptor Type                    | Binding Index |
| ----------------------- | ----------------------------------------- | ------------- |
| Sampler                 | VK_DESCRIPTOR_TYPE_SAMPLER                | 0             |
| CombinedTextureSampler  | VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER | 1             |
| SampledImage            | VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE          | 2             |
| StorageImage            | VK_DESCRIPTOR_TYPE_STORAGE_IMAGE          | 2             |
| UniformTexelBuffer      | VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER   | 2             |
| StorageTexelBuffer      | VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER   | 2             |
| ConstantBuffer_Read     | VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER         | 2             |
| StorageBuffer_Read      | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 2             |
| StorageBuffer_ReadWrite | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 2             |
| Unknown                 | Other                                     | 3             |

> `ACCELERATION_STRUCTURE` is excluded from the list of types since Slang by default uses the handle to a `RaytracingAccelerationStructure` as a GPU address, casting the handle to a `RaytracingAccelerationStructure`. This removes the need for a binding-slot of `RaytracingAccelerationStructure`.

### SPIR-V with `spvDescriptorHeapEXT`

When the `spvDescriptorHeapEXT` capability is requested (either via the `-capability` command-line option
or via the compilation API), Slang maps descriptor handles to the `SPV_EXT_descriptor_heap` extension
without declaring any explicit descriptor sets. Descriptor handles are lowered to `uint2` (unless
`spvBindlessTextureNV` is also enabled, in which case native texture/sampler handles keep their `uint64`
representation — see below).
For resources other than `CombinedTextureSampler`, Slang uses `uint2.x` as the index to access the global
sampler or resource heap. For `CombinedTextureSampler` handles, Slang uses `uint2.x` to index into the
resource heap to obtain the texture, and `uint2.y` to index into the sampler heap to obtain the sampler
state, and combines the objects with an `OpSampledImage` instruction.

If `spvBindlessTextureNV` is enabled alongside `spvDescriptorHeapEXT`, the two representations coexist:
a native bindless texture or sampler handle keeps its `uint64` representation and is converted with the
`SPV_NV_bindless_texture` opcodes, while all other descriptor handles use the `uint2` EXT-heap path
described above. Because a native `uint64` handle cannot hold a `uint2` heap index, converting an
explicit `ResourceDescriptorHeap[i]` / `SamplerDescriptorHeap[j]` index into a texture/sampler `.Handle`
is not supported in this configuration and is diagnosed at compile time; assign the heap entry directly
to the resource type (which loads it from the EXT heap) instead.

By default, when using the `spvDescriptorHeapEXT` capability, Slang reinterprets the resource or sampler
heap as an array of the requested resource type, whose stride is defined by the resource type and obtained
from the `OpConstantSizeOfEXT` instruction. The user can override this behavior and specify a different
stride with the `-spirv-resource-heap-stride` or `-spirv-sampler-heap-stride` compiler options. For
acceleration-structure entries, an explicit resource heap stride must be at least 8 bytes.

Alternatively, the `-spirv-unified-descriptor-heap-stride` option makes every resource descriptor-heap
runtime array use a single shared stride equal to the maximum of the image and buffer descriptor sizes,
so a heap that holds both buffers and images is indexed at the device's unified stride regardless of which
descriptor type a particular shader accesses. This affects only the default `OpConstantSizeOfEXT` path
(used when `-spirv-resource-heap-stride` is 0), so it is mutually exclusive with a non-zero
`-spirv-resource-heap-stride` (combining the two is an error). The sampler heap and acceleration-structure
entries are unaffected.

> **Note on `RaytracingAccelerationStructure`:** When the `spvDescriptorHeapEXT` capability is active and
> a `DescriptorHandle<RaytracingAccelerationStructure>` is dereferenced, Slang loads an
> `OpTypeAccelerationStructureKHR` descriptor directly from the descriptor heap. The heap is a runtime
> array of acceleration structures with an explicit stride of 8 bytes (the size of a device address),
> unless `-spirv-resource-heap-stride` selects a larger one. This requires either the
> `SPV_KHR_ray_tracing` or `SPV_KHR_ray_query` extension.

### WGSL with `wgsl_chromium_experimental_resource_table`

On WGSL, `DescriptorHandle<T>` is a `vec2<u32>`. By default Slang looks the handle up in a global
array of descriptors, as on SPIR-V, but core WGSL cannot declare an array of textures or samplers.

When the `wgsl_chromium_experimental_resource_table` capability is requested (for example with
`-capability wgsl_chromium_experimental_resource_table`), Slang instead lowers each lookup to the resource
table of Chromium's experimental bindless extension: the handle's `.x` component is the table index, and
the lookup becomes `getResource<T>(index)`. The output starts with
`enable chromium_experimental_resource_table;` and declares no heap bindings.

```slang
struct Material { Texture2D.Handle albedo; SamplerState.Handle smp; };
StructuredBuffer<Material> materials;
// ...
Material m = materials[i];
float4 c = m.albedo.Sample(m.smp, uv);
```

becomes (with Slang's generated names shortened)

```wgsl
textureSample(getResource<texture_2d<f32>>(m.albedo.x), getResource<sampler>(m.smp.x), uv)
```

The resource table holds sampled textures (including depth and multisampled textures) and samplers.
A handle to any other kind of resource (a storage texture, a buffer or a combined texture-sampler) is a
compile-time error under this capability. The extension is experimental: Dawn exposes it behind the
`chromium-experimental-sampling-resource-table` feature, which needs unsafe APIs to be allowed. A pipeline
created with `layout: 'auto'` enables the table itself; an explicit pipeline layout needs
`usesResourceTable: true`. Neither one creates or binds a table. The host creates a `GPUResourceTable`
with `device.createResourceTable`, puts each texture and sampler at the index its handle holds, and sets
the table on the pass before dispatch (`GPUComputePassEncoder.setResourceTable`).

Tint crashes on two shapes of code that use the table, and the crash takes down Chrome's GPU process
([Chromium issue 574322344](https://issues.chromium.org/issues/574322344)): (1) a `let` that holds a
texture from the table and is sampled with a sampler looked up inline, and (2) a texture from the table
passed to a function parameter. Slang avoids both: it emits each `getResource<T>(index)` call inside the
expression that uses it, and it inlines a function that receives a looked-up texture or sampler.
Textures and samplers from ordinary global bindings are still passed to functions as parameters.

### Custom Descriptor Fetch

If none of the above behaviors are desired, users can customize the conversion logic from descriptor handle
to resource objects by providing a `getDescriptorFromHandle` in user code. For example:

```slang
// All texture and buffer handles are defined in descriptor set 100.
[vk::binding(0, 100)]
__DynamicResource<__DynamicResourceKind.General> resourceHandles[];

// All sampler handles are defined in descriptor set 101.
[vk::binding(0, 101)]
__DynamicResource<__DynamicResourceKind.Sampler> samplerHandles[];

export T getDescriptorFromHandle<T>(DescriptorHandle<T> handle) where T : IOpaqueDescriptor
{
    __target_switch
    {
    case spirv:
        if (T.kind == DescriptorKind.Sampler)
            return samplerHandles[((uint2)handle).x].asOpaqueDescriptor<T>();
        else
            return resourceHandles[((uint2)handle).x].asOpaqueDescriptor<T>();
    default:
        return defaultGetDescriptorFromHandle(handle);
    }
}
```

Note that the `getDescriptorFromHandle` is not supposed to be called from the user code directly,
it will be automatically called by the compiler to dereference a `DescriptorHandle<T>` to get `T`.
Think about providing `getDescriptorFromHandle` as a way to override `operator->` for `DescriptorHandle<T>`.

> #### Note
>
> A custom `getDescriptorFromHandle` override is honored for every conversion except one: when both
> `spvBindlessTextureNV` and `spvDescriptorHeapEXT` are enabled, a native texture/sampler recovered from
> an explicit `ResourceDescriptorHeap[i]` / `SamplerDescriptorHeap[j]` index is loaded from the EXT heap
> directly, bypassing the override. This is required because the explicit index cannot be routed through
> the override's `(type, capability)`-keyed path without being reinterpreted as a native `uint64` handle.
> The override still applies to such a type's genuine `DescriptorHandle` values, and to all other types.

The `IOpaqueDescriptor` interface is defined as:

```slang
interface IOpaqueDescriptor
{
    /// The kind of the descriptor.
    static const DescriptorKind kind;
    static const DescriptorAccess descriptorAccess;
}
```

The user can call `defaultGetDescriptorFromHandle` function from their implementation of
`getDescriptorFromHandle` to dispatch to the default behavior.

Additionally, `defaultGetDescriptorFromHandle()` takes an optional argument whose type is `constexpr BindlessDescriptorOptions`. This parameter allows specifying alternative standard presets for how bindless-indexes are assigned. Note that this is currently only relevant to SPIR-V:

```slang
public enum BindlessDescriptorOptions
{
    None = 0,      /// Bind assuming regular binding model rules.
    VkMutable = 1, /// **Current Default** Bind assuming `VK_EXT_mutable_descriptor_type`
}
```

`None` provides the following `DefaultVkBindlessBindings` bindings for descriptor types:

| Enum Value              | Vulkan Descriptor Type                    | Binding Index |
| ----------------------- | ----------------------------------------- | ------------- |
| Sampler                 | VK_DESCRIPTOR_TYPE_SAMPLER                | 0             |
| CombinedTextureSampler  | VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER | 1             |
| SampledImage            | VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE          | 2             |
| StorageImage            | VK_DESCRIPTOR_TYPE_STORAGE_IMAGE          | 3             |
| UniformTexelBuffer      | VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER   | 4             |
| StorageTexelBuffer      | VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER   | 5             |
| ConstantBuffer_Read     | VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER         | 6             |
| StorageBuffer_Read      | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 7             |
| StorageBuffer_ReadWrite | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 7             |
| Unknown                 | Other                                     | 8             |

`VkMutable` provides the following `VkMutableBindlessBindings` bindings for descriptor types:

| Enum Value              | Vulkan Descriptor Type                    | Binding Index |
| ----------------------- | ----------------------------------------- | ------------- |
| Sampler                 | VK_DESCRIPTOR_TYPE_SAMPLER                | 0             |
| CombinedTextureSampler  | VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER | 1             |
| SampledImage            | VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE          | 2             |
| StorageImage            | VK_DESCRIPTOR_TYPE_STORAGE_IMAGE          | 2             |
| UniformTexelBuffer      | VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER   | 2             |
| StorageTexelBuffer      | VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER   | 2             |
| ConstantBuffer_Read     | VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER         | 2             |
| StorageBuffer_Read      | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 2             |
| StorageBuffer_ReadWrite | VK_DESCRIPTOR_TYPE_STORAGE_BUFFER         | 2             |
| Unknown                 | Other                                     | 3             |

The `kind` and `descriptorAccess` constants allow user code to fetch resources from different locations depending on the type and access of the resource being requested. The `DescriptorKind` and
`DescriptorAccess` enums are defined as:

```slang
enum DescriptorKind
{
    Unknown, /// Unknown descriptor kind.
    Texture, /// A texture descriptor.
    CombinedTextureSampler, /// A combined texture and sampler state descriptor.
    ConstantBuffer, /// A constant buffer descriptor.
    StorageBuffer, /// A storage buffer descriptor.
    Buffer = StorageBuffer, /// Deprecated. Use `StorageBuffer` instead.
    Sampler, /// A sampler state descriptor.
    AccelerationStructure, /// A ray tracing acceleration structure descriptor.
    UniformTexelBuffer, /// A uniform texel buffer descriptor (read-only).
    StorageTexelBuffer /// A storage texel buffer descriptor (read-write).
}

enum DescriptorAccess
{
    Unknown = -1,
    Read = 0,
    Write = 2,
    ReadWrite = 1,
    RasterizerOrdered = 3,
    Feedback = 4,
}
```

By default, the value of a `DescriptorHandle<T>` object is assumed to be dynamically uniform across all
execution threads. If this is not the case, the user is required to mark the `DescriptorHandle` as `nonuniform`
_immediately_ before dereferencing it:

```slang
void test(DescriptorHandle<Texture2D> t)
{
    nonuniform(t)->Sample(...);
}
```

If the resource pointer value is not uniform and `nonuniform` is not called, the result may be
undefined.

## Extensions

Slang allows defining additional methods for a type outside its initial definition. For example, suppose we already have a type defined:

```slang
struct MyType
{
    int field;
    int get() { return field; }
}
```

You can extend `MyType` with new method members:

```slang
extension MyType
{
    float getNewField() { return newField; }
}
```

All locations that see the definition of the `extension` can access the new members:

```slang
void test()
{
    MyType t;
    float val = t.getNewField();
}
```

This feature is similar to extensions in Swift and extension methods in C#.

> #### Note:
>
> You can only extend a type with additional methods. Extending with additional data fields is not allowed.

## Multi-level break

Slang allows `break` statements with a label to jump into any ancestor control flow break points, and not just the immediate parent.
Example:

```slang
outer:
for (int i = 0; i < 5; i++)
{
    inner:
    for (int j = 0; j < 10; j++)
    {
        if (someCondition)
            break outer;
    }
}
```

## Force inlining

Most downstream shader compilers will inline all function calls. However, you can instruct the Slang compiler to do the inlining
by using the `[ForceInline]` decoration:

```slang
[ForceInline]
int f(int x) { return x + 1; }
```

## Error handling

Slang supports an error handling mechanism that is superficially similar to
exceptions in many other languages, but has some unique characteristics.

In contrast to C++ exceptions, this mechanism makes the control flow of errors
more explicit, and the performance characteristics are similar to adding an
if-statement after every potentially throwing function call to check and handle
the error.

In order to be able to throw an error, a function must declare the type of that
error with `throws`:

```slang
enum MyError
{
    Failure,
    CatastrophicFailure
}

int f() throws MyError
{
    if (computerIsBroken())
        throw MyError.CatastrophicFailure;
    return 42;
}
```

Currently, functions may only throw a single type of error.

To call a function that may throw, you must prepend it with `try`:

```slang
let result = try f();
```

If you don't catch the `try`, related errors are re-thrown and the calling
function must declare that it `throws` that error type:

```slang
void g() throws MyError
{
    // This would not compile if `g()` wasn't declared to throw MyError as well.
    let result = try f();
    printf("Success: %d\n", result);
}
```

To catch an error, you can use a `do-catch` statement:

```slang
void g()
{
    do
    {
        let result = try f();
        printf("Success: %d\n", result);
    }
    catch(err: MyError)
    {
        printf("Not good!\n");
    }
}
```

You can chain multiple catch statements for different types of errors.

A shader entry point function may not have a `throws` declaration, since it is
invoked by the pipeline rather than by other Slang code. An entry point that
calls a throwing function must handle the error with a `do-catch` statement.

## Special Scoping Syntax

Slang supports three special scoping constructs to allow users to mix in custom decorators and content in the shader code. These constructs allow a rendering engine to define custom metadata in the shader, or map engine-specific block syntax to a meaningful block that is understood by the compiler via proper `#define`s.

### `__ignored_block`

An ignored block will be parsed and ignored by the compiler:

```slang
__ignored_block
{
    arbitrary content in the source file,
    will be ignored by the compiler as if it is a comment.
    Can have nested {} here.
}
```

### `__transparent_block`

Symbols defined in a transparent block will be treated as if they are defined
in the parent scope:

```slang
struct MyType
{
    __transparent_block
    {
        int myFunc() { return 0; }
    }
}
```

Is equivalent to:

```slang
struct MyType
{
    int myFunc() { return 0; }
}
```

### `__file_decl`

Symbols defined in a `__file_decl` will be treated as if they are defined in
the global scope. However, symbols defined in different `__file_decl`s are not visible
to each other. For example:

```slang
__file_decl
{
    void f1()
    {
    }
}
__file_decl
{
    void f2()
    {
        f1(); // error: f1 is not visible from here.
    }
}
```

## Lambda Expressions (Experimental)

> **Note:** Lambda support is experimental. Syntax and capture semantics may change in future versions.

Slang supports lambda expressions for passing small callable values to higher-order functions. A lambda has the form:

```slang
(parameterList) => expression
(parameterList) => { statements; return expression; }
```

Parameter types must be written explicitly. In the single-expression form, the expression's type is the return type. In the block form, all `return` statements must return the same type.

### Basic usage

Lambdas implement the `IFunc<TReturn, TArgs...>` interface (or `IMutatingFunc<...>` for mutating variants). Any function or method that takes an `IFunc` can be called with a matching lambda:

```slang
struct Matrix
{
    float data[16];

    [mutating]
    void map(IFunc<float, float> f)
    {
        for (int i = 0; i < 16; ++i)
            data[i] = f(data[i]);
    }
}

void scale(inout Matrix m)
{
    int c = 2;
    m.map((float x) => (float)(x * c));
}
```

### Coercion to `IFunc`

A lambda is implicitly converted to `IFunc<TReturn, TArgs...>` when passed to a function expecting that interface. Lambdas passed as `IFunc` may capture variables from the enclosing scope:

```slang
func apply(f: IFunc<float, float>) -> float
{
    return f(2.0);
}

float scale = 3;
let result = apply((float x) => x * scale);  // OK: 'scale' is captured
```

### Coercion to `functype`

Lambdas can also be passed to functions expecting an explicit function type spelled with the `functype` keyword. Unlike `IFunc`, `functype` is more restrictive: only **non-capturing** lambdas can coerce to `functype`. A lambda that references any variable from the enclosing scope cannot coerce and the compiler reports an error:

```slang
func sum(f: functype(int, int) -> float) -> float
{
    return f(2, 3);
}

let result = sum((int x, int y) => x + y); // OK: no captures, result == 5.0

int bias = 1;
let result2 = sum((int x, int y) => x + y + bias); // error: capturing lambda cannot coerce to functype
```

Parameter types must also match the `functype` signature exactly. The return type may be implicitly converted (for example, a lambda returning `int` can satisfy a `functype` with return type `float`).

### Capture semantics

A lambda body may reference variables from the enclosing scope. **Captured variables are read-only inside the lambda body.** Attempting to assign to a captured variable is an error:

```slang
int c = 2;
let f = (int x) => { c = x; return 0; };  // error: cannot assign to captured 'c'
```

If you need to mutate state, pass the state as a parameter or accumulate the result and assign after the lambda returns.

### Interaction with generic type inference

Lambdas participate in generic-argument inference. A generic function whose parameter is a function type can infer the generic argument from the lambda's return type:

```slang
func foo<let N : int>(f: functype() -> vector<float, N>) -> vector<float, N>
{
    return f();
}

let v1 = foo(() => 2);                    // 2 is implicitly converted to vector<float, 1>; infers N = 1
let v2 = foo(() => vector<float, 1>(3));  // infers N = 1 explicitly
```

Named function-object types (conforming to `IFunc`) work in the same position as lambdas.

### Limitations

- Lambdas are experimental; supported targets currently include SPIR-V, the CPU backend, and the Slang interpreter. Other targets may reject some lambda forms.
- Captured variables are read-only (see above).
- Each lambda expression has a unique anonymous type; two lambdas with the same signature are not directly interconvertible.

## User-Defined Attributes (Experimental)

In addition to many system-defined attributes, users can define their own custom attribute types to be used in the `[UserDefinedAttribute(args...)]` syntax. The following example shows how to define a custom attribute type.

```slang
[__AttributeUsage(_AttributeTargets.Var)]
struct MaxValueAttribute
{
    int value;
    string description;
};

[MaxValue(12, "the scale factor")]
uniform int scaleFactor;
```

In the above code, the `MaxValueAttribute` struct type is decorated with the `[__AttributeUsage]` attribute, which informs that `MaxValueAttribute` type should be interpreted as a definition for a user-defined attribute, `[MaxValue]`, that can be used to decorate all variables or fields. The members of the struct define the argument list for the attribute.

The `scaleFactor` uniform parameter is declared with the user-defined `[MaxValue]` attribute, providing two arguments for `value` and `description`.

The `_AttributeTargets` enum is used to restrict the types of declarations the attribute can apply to. Possible values of `_AttributeTargets` can be `Function`, `Param`, `Struct` or `Var`.

The usage of user-defined attributes can be queried via Slang's reflection API through `TypeReflection` or `VariableReflection`'s `getUserAttributeCount`, `getUserAttributeByIndex`, and `findUserAttributeByName` methods.
