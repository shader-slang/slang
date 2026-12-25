//TEST:SIMPLE(diag=CHECK): -target hlsl -entry computeMain -stage compute

// Test if InheritanceDecl fail to conform to parent capabilities

// subtype supports a target that the supertype does not, no error
[require(hlsl)]
interface IFoo0
{
}
[require(hlsl)]
[require(spirv)]
struct Foo0 : IFoo0
{
}

// subtype lacks a target of the supertype
[require(hlsl)]
[require(spirv)]
interface IFoo1
//CHECK:  ^^^^^ see declaration of 'IFoo1'
{
}
[require(hlsl)]
struct Foo1 : IFoo1
/*CHECK:
       ^^^^ subtype missing target/stage support
       ^^^^ subtype 'Foo1' must support every target/stage that the supertype supports; 'Foo1' is missing 'spirv'
*/
{
}

// subtype is superset
[require(sm_4_0)]
interface IFoo2
//CHECK:  ^^^^^ see declaration of 'IFoo2'
{
}
[require(sm_5_0)]
struct Foo2 : IFoo2
/*CHECK:
       ^^^^ capability incompatible with supertype
       ^^^^ 'Foo2' uses capability 'sm_5_0' that is incompatable with the supertype
*/
{
}

// subtype is subset, no error
[require(sm_5_0)]
interface IFoo3
{
}
[require(sm_4_0)]
struct Foo3 : IFoo3
{
}

// subtype lacks a stage of the supertype
[require(hlsl, compute)]
interface IFoo4
//CHECK:  ^^^^^ see declaration of 'IFoo4'
{
}
[require(hlsl, fragment)]
struct Foo4 : IFoo4
/*CHECK:
       ^^^^ subtype missing target/stage support
       ^^^^ subtype 'Foo4' must support every target/stage that the supertype supports; 'Foo4' is missing 'compute'
*/
{
}

// subtype lacks a stage of the supertype
[require(fragment)]
[require(vertex)]
interface IFoo5
//CHECK:  ^^^^^ see declaration of 'IFoo5'
{
}
[require(fragment)]
struct Foo5 : IFoo5
/*CHECK:
       ^^^^ subtype missing target/stage support
       ^^^^ subtype 'Foo5' must support every target/stage that the supertype supports; 'Foo5' is missing 'vertex'
*/
{
}

[require(hlsl)]
[numthreads(1,1,1)]
void computeMain()
{
}
