// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

//TEST:INTERPRET(hgvm): -api vulkan

// HGVM specializes device kernels with lambda types named by the host program. Consider a lambda
// declared inside a constructor, an overloaded method, or a variadic generic method: none of these
// parents has a source path that reflection lookup can resolve to exactly one declaration, so the
// lambda must be identified by its declaration rather than by re-parsing a qualified name.

import slang.runtime;

struct Filler
{
    RWStructuredBuffer<uint> values;

    // A lambda in a constructor: the parent is named `$init`, which no qualified path can spell.
    [host]
    __init(RWStructuredBuffer<uint> values, uint value)
    {
        this.values = values;
        Grid(4u).dispatch((uint i) => { values[i] = value; });
    }

    // A second constructor overload with its own lambda.
    [host]
    __init(RWStructuredBuffer<uint> values, uint value, uint stride)
    {
        this.values = values;
        Grid(4u).dispatch((uint i) => { values[i] = value + stride * i; });
    }

    // Two overloads with the same parameter count give their lambdas the same local name,
    // `_slang_Lambda_add_1`, so only the enclosing signature distinguishes them.
    [host]
    void add(uint amount)
    {
        let values = this.values;
        Grid(4u).dispatch((uint i) => { values[i] += amount; });
    }

    [host]
    void add(int amount)
    {
        let values = this.values;
        Grid(4u).dispatch((uint i) => { values[i] = uint(int(values[i]) + amount); });
    }
}

// A lambda in a variadic generic function. Its type is specialized by the whole pack.
[host]
void storeCount<each T>(RWStructuredBuffer<uint> values, expand each T args)
{
    uint count = countof(T);
    Grid(4u).dispatch((uint i) => { values[i] = count; });
}

// Packs at two generic levels. `Layer<int, float>.forward<bool>` and
// `Layer<int>.forward<float, bool>` flatten to the same argument list, so the identity keeps
// one argument group per generic level.
struct Layer<each T>
{
    [host]
    void forward<each U>(RWStructuredBuffer<uint> values, uint base)
    {
        uint t = countof(T);
        uint u = countof(U);
        Grid(4u).dispatch((uint i) => { values[i] = base + t * 10 + u; });
    }
}

[host]
void main()
{
    let values = RWStructuredBuffer<uint>::alloc(4);

    var filler = Filler(values, 5u);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 5u);

    filler = Filler(values, 1u, 2u);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 1u + 2u * i);

    filler.add(3u);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 4u + 2u * i);

    filler.add(-1);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 3u + 2u * i);

    storeCount(values, 1, 2.0f, true);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 3u);

    storeCount(values);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 0u);

    Layer<int, float>().forward<bool>(values, 100u);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 121u);

    Layer<int>().forward<float, bool>(values, 200u);
    for (uint i = 0; i < 4; ++i)
        assert(readBack(values, i) == 212u);
}
