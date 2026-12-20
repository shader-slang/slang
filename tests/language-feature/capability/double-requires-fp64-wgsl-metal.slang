// WGSL and Metal have no 64-bit floating-point type, so `double` requires the `fp64` capability.
// A use of `double` reachable from an entry point is reported as a capability error at the user's
// code. The check runs before optimization, so a `double` that would fold away is reported too.
// A struct's instance fields count wherever a value of the struct type is used (CASE 3-4, 8-10,
// 14, 18). A resource field counts through its element type only, because type legalization
// moves the field out of the struct but Metal keeps it in a parameter block's argument buffer
// (CASE 16, 21). The default value of an omitted argument counts at the call (CASE 11-12), and
// the initializer of a static variable counts where the variable is read (CASE 19-20). A
// conformance linked with `-conformance` is checked against the target when it is created
// (CASE 22-23), including through an inherited interface's witness table (CASE 25) and once
// per conformance witness (CASE 32). An array of handles counts through its element type as a
// single handle does (CASE 28), and a texture's element too (CASE 33). The C source target has
// no `fp64` either (the CASE 0 line run with `-target c`). CASE 15-17, 24 and 27 must compile,
// and the CASE 16 (cuda) and CASE 22/23 (spirv) lines run as fp64-target controls.
//DIAGNOSTIC_TEST:SIMPLE(diag=BUFFER, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=BUFFER, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=PARAM, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=1
//DIAGNOSTIC_TEST:SIMPLE(diag=PARAM, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=1
//DIAGNOSTIC_TEST:SIMPLE(diag=FOLDED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=2
//DIAGNOSTIC_TEST:SIMPLE(diag=FOLDED, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=2
//DIAGNOSTIC_TEST:SIMPLE(diag=FIELD, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=3
//DIAGNOSTIC_TEST:SIMPLE(diag=FIELD, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=3
//DIAGNOSTIC_TEST:SIMPLE(diag=NESTED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=4
//DIAGNOSTIC_TEST:SIMPLE(diag=NESTED, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=4
//DIAGNOSTIC_TEST:SIMPLE(diag=CBUFFER, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=5
//DIAGNOSTIC_TEST:SIMPLE(diag=CBUFFER, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=5
//DIAGNOSTIC_TEST:SIMPLE(diag=CALL, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=6
//DIAGNOSTIC_TEST:SIMPLE(diag=CALL, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=6
//DIAGNOSTIC_TEST:SIMPLE(diag=MATRIX, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=7
//DIAGNOSTIC_TEST:SIMPLE(diag=MATRIX, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=7
//DIAGNOSTIC_TEST:SIMPLE(diag=GENERIC, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=8
//DIAGNOSTIC_TEST:SIMPLE(diag=GENERIC, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=8
//DIAGNOSTIC_TEST:SIMPLE(diag=INHERITED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=9
//DIAGNOSTIC_TEST:SIMPLE(diag=INHERITED, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=9
//DIAGNOSTIC_TEST:SIMPLE(diag=MEMBER, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=10
//DIAGNOSTIC_TEST:SIMPLE(diag=MEMBER, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=10
//DIAGNOSTIC_TEST:SIMPLE(diag=DEFAULT, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=11
//DIAGNOSTIC_TEST:SIMPLE(diag=DEFAULT, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=11
//DIAGNOSTIC_TEST:SIMPLE(diag=CASTDEFAULT, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=12
//DIAGNOSTIC_TEST:SIMPLE(diag=CASTDEFAULT, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=12
//DIAGNOSTIC_TEST:SIMPLE(diag=GLSLMUL, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=13
//DIAGNOSTIC_TEST:SIMPLE(diag=GLSLMUL, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=13
//DIAGNOSTIC_TEST:SIMPLE(diag=GATED, non-exhaustive): -target spirv -entry computeMain -stage compute -DCASE=14
//DIAGNOSTIC_TEST:SIMPLE(diag=GATED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=14
//DIAGNOSTIC_TEST:SIMPLE(diag=ASSOC, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=18
//DIAGNOSTIC_TEST:SIMPLE(diag=ASSOC, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=18
//DIAGNOSTIC_TEST:SIMPLE(diag=EXPLICIT, exit-code=0): -target wgsl -entry computeMain -stage compute -DCASE=15
//DIAGNOSTIC_TEST:SIMPLE(diag=EXPLICIT, exit-code=0): -target metal -entry computeMain -stage compute -DCASE=15
//DIAGNOSTIC_TEST:SIMPLE(diag=RESOURCE, exit-code=0): -target wgsl -entry computeMain -stage compute -DCASE=16
//DIAGNOSTIC_TEST:SIMPLE(diag=RESOURCE, exit-code=0): -target metal -entry computeMain -stage compute -DCASE=16
//DIAGNOSTIC_TEST:SIMPLE(diag=RESOURCE, exit-code=0): -target cuda -entry computeMain -stage compute -DCASE=16
//DIAGNOSTIC_TEST:SIMPLE(diag=QUALIFIER, exit-code=0): -target wgsl -entry computeMain -stage compute -DCASE=17
//DIAGNOSTIC_TEST:SIMPLE(diag=QUALIFIER, exit-code=0): -target metal -entry computeMain -stage compute -DCASE=17
//DIAGNOSTIC_TEST:SIMPLE(diag=STATIC, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=19
//DIAGNOSTIC_TEST:SIMPLE(diag=STATIC, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=19
//DIAGNOSTIC_TEST:SIMPLE(diag=STATICMEMBER, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=20
//DIAGNOSTIC_TEST:SIMPLE(diag=STATICMEMBER, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=20
//DIAGNOSTIC_TEST:SIMPLE(diag=PBLOCK, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=21
//DIAGNOSTIC_TEST:SIMPLE(diag=PBLOCK, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=21
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFMETHOD, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=22 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFMETHOD, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=22 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFFIELD, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=23 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFFIELD, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=23 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFFIELDOK, exit-code=0): -target spirv -entry computeMain -stage compute -DCASE=23 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFOK, exit-code=0): -target wgsl -entry computeMain -stage compute -DCASE=24 -conformance "FloatValue:IValue=0" -conformance "IntValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFOK, exit-code=0): -target metal -entry computeMain -stage compute -DCASE=24 -conformance "FloatValue:IValue=0" -conformance "IntValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFOK, exit-code=0): -target spirv -entry computeMain -stage compute -DCASE=22 -conformance "FloatValue:IValue=0" -conformance "DoubleValue:IValue=1"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFRECUR, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=25 -conformance "SDerived:IBase=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFRECUR, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=25 -conformance "SDerived:IBase=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFVAL, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=26 -conformance "DBoxG:IBoxG=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFVAL, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=26 -conformance "DBoxG:IBoxG=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFVAL, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=26 -conformance "DBoxT:IBoxT=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFVAL, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=26 -conformance "DBoxT:IBoxT=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFRECUROK, exit-code=0): -target wgsl -entry computeMain -stage compute -DCASE=27 -conformance "SDerived:IBase=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFRECUROK, exit-code=0): -target metal -entry computeMain -stage compute -DCASE=27 -conformance "SDerived:IBase=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=ARRAYPB, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=28
//DIAGNOSTIC_TEST:SIMPLE(diag=ARRAYPB, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=28
//DIAGNOSTIC_TEST:SIMPLE(diag=BUFFER, non-exhaustive): -target c -entry computeMain -stage compute -DCASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSTATIC, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=29 -conformance "SStatic:IStatic=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSTATIC, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=29 -conformance "SStatic:IStatic=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFGEN, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=30 -conformance "SCalc:ICalc=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFGEN, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=30 -conformance "SCalc:ICalc=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSPEC, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=31 -conformance "SBar:IBar=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSPEC, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=31 -conformance "SBar:IBar=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSAME, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=32 -conformance "SBox:IBoxPair=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFSAME, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=32 -conformance "SBox:IBoxPair=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=TEXPB, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=33
//DIAGNOSTIC_TEST:SIMPLE(diag=TEXPB, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=33
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFEXT, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=34
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFEXT, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=34
//DIAGNOSTIC_TEST:SIMPLE(diag=GROUPB, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=35
//DIAGNOSTIC_TEST:SIMPLE(diag=GROUPB, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=35
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFDERIVED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=36 -conformance "SDerivedD:IDerivedD=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=CONFDERIVED, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=36 -conformance "SDerivedD:IDerivedD=0"
//DIAGNOSTIC_TEST:SIMPLE(diag=QUALGATED, non-exhaustive): -target wgsl -entry computeMain -stage compute -DCASE=37
//DIAGNOSTIC_TEST:SIMPLE(diag=QUALGATED, non-exhaustive): -target metal -entry computeMain -stage compute -DCASE=37

#if (CASE == 0)

RWStructuredBuffer<double> buffer;

[numthreads(1, 1, 1)]
void computeMain()
/*BUFFER:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    buffer[2] = buffer[0] + buffer[1];
/*BUFFER:
    ^^^^^^ see using of 'double'
*/
}

#elif (CASE == 1)

RWStructuredBuffer<float> outputBuffer;

void storeValue(double v)
{
    outputBuffer[0] = (float)v;
}

[numthreads(1, 1, 1)]
void computeMain()
/*PARAM:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    storeValue(0.0LF);
/*PARAM:
    ^^^^^^^^^^ see using of 'double'
*/
}

#elif (CASE == 2)

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*FOLDED:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = (float)(1.5LF);
/*FOLDED:
                             ^ see using of 'double'
*/
}

#elif (CASE == 3)

// Only `a` is read, but declaring `S` for the buffer also declares the `double` field.
struct S
{
    float a;
    double b;
//FIELD:   ^ see using of 'double'
};

RWStructuredBuffer<S> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*FIELD:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].a;
}

#elif (CASE == 4)

struct Inner
{
    double x;
//NESTED:  ^ see using of 'double'
};

struct Outer
{
    float a;
    Inner inner;
};

RWStructuredBuffer<Outer> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*NESTED:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].a;
}

#elif (CASE == 5)

// Only `offset` is read, but declaring the constant buffer also declares `scale`.
cbuffer Constants
{
    double scale;
/*CBUFFER:
           ^^^^^ see using of 'double'
*/
    float offset;
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CBUFFER:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = offset;
}

#elif (CASE == 6)

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*CALL:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = (float)sqrt(double(outputBuffer[1]));
/*CALL:
                                 ^ see using of 'double'
*/
}

#elif (CASE == 7)

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*MATRIX:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    double2x2 m = double2x2(
/*MATRIX:
    ^^^^^^^^^ see using of 'double'
*/
        double(outputBuffer[0]),
        double(outputBuffer[1]),
        double(outputBuffer[2]),
        double(outputBuffer[3]));
    outputBuffer[0] = (float)mul(m, m)[1][1];
}

#elif (CASE == 8)

struct Pair<T>
{
    T first;
    double second;
//GENERIC: ^^^^^^ see using of 'double'
};

RWStructuredBuffer<Pair<float>> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*GENERIC:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].first;
}

#elif (CASE == 9)

struct Base
{
    double d;
/*INHERITED:
           ^ see using of 'double'
*/
};

struct Derived : Base
{
    float a;
};

RWStructuredBuffer<Derived> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*INHERITED:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].a;
}

#elif (CASE == 10)

struct Outer<T>
{
    struct Inner
    {
        double d;
//MEMBER:      ^ see using of 'double'
        float f;
    };
};

RWStructuredBuffer<Outer<int>.Inner> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*MEMBER:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].f;
}

#elif (CASE == 11)

RWStructuredBuffer<float> outputBuffer;

float scaled(float x = (float)(double(outputBuffer[2]) * 2.0LF))
/*DEFAULT:
                              ^ see using of 'double'
*/
{
    return x;
}

[numthreads(1, 1, 1)]
void computeMain()
/*DEFAULT:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = scaled();
}

#elif (CASE == 12)

RWStructuredBuffer<float> outputBuffer;

// A cast that selects a constructor fills in the constructor's default arguments, like a call.
struct Wide
{
    float v;
    __init(float a, float s = (float)(double(outputBuffer[2]) * 2.0LF)) { v = a * s; }
/*CASTDEFAULT:
                                     ^ see using of 'double'
*/
};

[numthreads(1, 1, 1)]
void computeMain()
/*CASTDEFAULT:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = ((Wide)outputBuffer[1]).v;
}

#elif (CASE == 13)

import glsl;

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*GLSLMUL:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    double3x3 m = double3x3(1, 0, 0, 0, 1, 0, 0, 0, 1);
/*GLSLMUL:
    ^^^^^^^^^ see using of 'double'
*/
    double3x3 n = m;
    m *= n;
    outputBuffer[0] = (float)m[0][0];
}

#elif (CASE == 14)

// The field rule applies to every capability: `H` is available only on HLSL, so a struct that
// contains an `H` is too, even when only another field is read.
[require(hlsl)]
struct H
{
    int x;
};

struct S
{
    float a;
    H h;
/*GATED:
      ^ see using of 'H'
*/
};

RWStructuredBuffer<S> sb;

[numthreads(1, 1, 1)]
void computeMain()
/*GATED:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    sb[0].a = 1;
}

#elif (CASE == 15)

// A call that passes the argument does not evaluate the `double` default value, so it compiles.
RWStructuredBuffer<float> outputBuffer;

float scaled(float x = (float)(double(outputBuffer[2]) * 2.0LF))
{
    return x;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = scaled(outputBuffer[1]);
}

#elif (CASE == 16)

// Type legalization moves resource fields out of the struct, so declaring `G` declares neither
// `b` nor `rw`, and their types' requirements do not apply to code that only uses `o`. Metal keeps
// parameter-block resources in its argument buffer, but these element types need nothing Metal
// lacks.
struct G
{
    Buffer<float> b;
    RWBuffer<float> rw;
    RWStructuredBuffer<float> o;
};

ParameterBlock<G> g;

[numthreads(1, 1, 1)]
void computeMain()
{
    g.o[0] = 1;
}

#elif (CASE == 17)

// A generic struct that only qualifies a name declares no value of itself, so its `double`
// field adds nothing to code that uses `Outer<int>.Inner` or calls `Outer<float>.one()`.
struct Outer<T>
{
    double unused;
    struct Inner
    {
        float f;
    };
    static float one() { return 1.0; }
};

RWStructuredBuffer<Outer<int>.Inner> sb;

[numthreads(1, 1, 1)]
void computeMain()
{
    sb[0].f = Outer<float>.one();
}

#elif (CASE == 18)

// Two specializations of one generic struct can have different field types. `Box<A>` is walked
// first and has no `double`; `Box<B>` must still be walked, because its `T.Assoc` field is `double`.
interface IFoo
{
    associatedtype Assoc;
}
struct A : IFoo
{
    typedef float Assoc;
}
struct B : IFoo
{
    typedef double Assoc;
}
struct Box<T : IFoo>
{
    float a;
    T.Assoc f;
//ASSOC:    ^ see using of 'double'
};
struct Pair
{
    Box<A> x;
    Box<B> y;
};

RWStructuredBuffer<Pair> sb;
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
/*ASSOC:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = sb[0].x.a;
}

#elif (CASE == 19)

// The entry point reads `kScale`, so the initializer that computes it runs for the entry point.
RWStructuredBuffer<float> outputBuffer;

static float kScale = (float)(double(outputBuffer[1]) * 2.0LF);
//STATIC:                    ^ see using of 'double'

[numthreads(1, 1, 1)]
void computeMain()
/*STATIC:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = kScale;
}

#elif (CASE == 20)

// The same holds for a static member of a struct.
RWStructuredBuffer<float> outputBuffer;

struct Settings
{
    static float scale = (float)(double(outputBuffer[1]) * 2.0LF);
//STATICMEMBER:                 ^ see using of 'double'
};

[numthreads(1, 1, 1)]
void computeMain()
/*STATICMEMBER:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    outputBuffer[0] = Settings.scale;
}

#elif (CASE == 21)

// `wide` is never used, but Metal keeps it in the parameter block's argument buffer.
struct Globals
{
    RWStructuredBuffer<double> wide;
//PBLOCK:                      ^^^^ see using of 'double'
    RWStructuredBuffer<float> output;
};

ParameterBlock<Globals> globals;

[numthreads(1, 1, 1)]
void computeMain()
/*PBLOCK:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    globals.output[0] = 1.0f;
}

#elif (CASE >= 22 && CASE <= 24)

// No entry point names `DoubleValue` or `IntValue`, but `-conformance` links each of them, with
// its fields and methods, for dynamic dispatch.
interface IValue
{
    float get();
}

struct FloatValue : IValue
{
    float v;
    float get() { return v; }
};

#if (CASE == 22)
struct DoubleValue : IValue
/*CONFMETHOD:
       ^^^^^^^^^^^ dependencies not compatible on target
*/
{
    float v;
    float get() { return (float)(double(v) * 2.0LF); }
//CONFMETHOD:                   ^ see using of 'double'
};
#elif (CASE == 23)
struct DoubleValue : IValue
/*CONFFIELD:
       ^^^^^^^^^^^ dependencies not compatible on target
*/
{
    double v;
/*CONFFIELD:
           ^ see using of 'double'
*/
    float get() { return v > 0.0LF ? 1.0f : 0.0f; }
};
#else
struct IntValue : IValue
{
    int v;
    float get() { return float(v); }
};
#endif

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uniform int id)
{
    IValue value = createDynamicObject<IValue>(id, 1.0f);
    outputBuffer[0] = value.get();
}

#elif (CASE == 25 || CASE == 27)

// A conformance for a base interface satisfied through an intermediate interface reaches the
// implementation through the inherited witness table; CASE 27 is the same chain with no double.
interface IBase
{
    float get();
}

interface IDerived : IBase
{
}

#if (CASE == 25)
struct SDerived : IDerived
/*CONFRECUR:
       ^^^^^^^^ dependencies not compatible on target
*/
{
    float get() { return (float)(1.0LF); }
//CONFRECUR:                    ^ see using of 'double'
};
#else
struct SDerived : IDerived
{
    float get() { return 1.0f; }
};
#endif

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 28)

// An array of handles unwraps to its element type, so the double element of an unused
// array-of-buffer field of a parameter block counts.
struct ArrayGlobals
{
    RWStructuredBuffer<double> wide[2];
//ARRAYPB:                     ^^^^ see using of 'double'
    RWStructuredBuffer<float> output;
};

ParameterBlock<ArrayGlobals> arrayGlobals;

[numthreads(1, 1, 1)]
void computeMain()
/*ARRAYPB:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    arrayGlobals.output[0] = 1.0f;
}

#elif (CASE == 26)

// An associated type is satisfied through a val witness, which links the satisfying type — and,
// when the type has a constraint, the methods of the type satisfying the constraint. No entry
// point names `DGetter`, `DBoxG` or the `double` of `DBoxT`.
// The two runs share the CONFVAL expectations on purpose: the constraint-witness run and the
// bare-type run must each emit both lines, so a regression that stops diagnosing either path
// fails its lane.
//CONFVAL: dependencies not compatible on target
//CONFVAL: see using of 'double'
interface IGetter
{
    float get();
}

interface IBoxG
{
    associatedtype G : IGetter;
}

interface IBoxT
{
    associatedtype T;
}

struct DGetter : IGetter
{
    float v;
    float get() { return (float)(double(v) * 2.0LF); }
};

struct DBoxG : IBoxG
{
    typedef DGetter G;
};

struct DBoxT : IBoxT
{
    typedef double T;
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 29)

// A static requirement's implementation is in the linked witness table like any other.
//CONFSTATIC: dependencies not compatible on target
//CONFSTATIC: see using of 'double'
interface IStatic
{
    static float make();
}

struct SStatic : IStatic
{
    static float make() { return (float)(1.0LF); }
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 30)

// A requirement declared inside a generic wrapper is keyed by its inner declaration; the
// implementation is a plain declaration and its requirements count like any other.
//CONFGEN: dependencies not compatible on target
//CONFGEN: see using of 'double'
interface ICalc
{
    static float calc<let N : uint>();
}

struct SCalc : ICalc
{
    static float calc<let N : uint>() { return (float)(1.0LF); }
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 31)

// Two associated types constrained to different specializations of one generic interface are
// walked separately: the walk is bounded per (witness, interface) pair, so the same
// interface reached through two different conformance witnesses is walked for each.
//CONFSPEC: dependencies not compatible on target
//CONFSPEC: see using of 'double'
interface IFoo<T>
{
    float get();
}

interface IBar
{
    associatedtype A : IFoo<int>;
    associatedtype B : IFoo<float>;
}

struct DGetInt : IFoo<int>
{
    float get() { return 1.0f; }
};

struct DGetFloat : IFoo<float>
{
    float get() { return (float)(1.0LF); }
};

struct SBar : IBar
{
    typedef DGetInt A;
    typedef DGetFloat B;
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 32)

//CONFSAME: dependencies not compatible on target
//CONFSAME: see using of 'double'
// Two associated types constrained to the same interface resolve their requirements through
// two different conformance witnesses; each witness's implementations are walked, so the
// double in DGetB.get counts too.
interface IGetterPair
{
    float get();
}

interface IBoxPair
{
    associatedtype A : IGetterPair;
    associatedtype B : IGetterPair;
}

struct DGetA : IGetterPair
{
    float get() { return 1.0f; }
};

struct DGetB : IGetterPair
{
    float get() { return (float)(1.0LF); }
};

struct SBox : IBoxPair
{
    typedef DGetA A;
    typedef DGetB B;
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 33)

// A texture is a resource whose element type counts through the same rule as a buffer's; this
// pins the branch of the element-type helper that a buffer does not reach.
struct TexGlobals
{
    Texture2D<double> tex;
//TEXPB:              ^^^ see using of 'double'
    RWStructuredBuffer<float> output;
};

ParameterBlock<TexGlobals> texGlobals;

[numthreads(1, 1, 1)]
void computeMain()
/*TEXPB:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    texGlobals.output[0] = 1.0f;
}

#elif (CASE == 34)

// A static member declared in an extension counts like one declared in the type: the entry
// point reads it, so the initializer's requirements apply.
struct ExtSettings
{
};

extension ExtSettings
{
    static float scale = (float)(1.0LF);
//CONFEXT:                      ^ see using of 'double'
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = ExtSettings.scale;
}

#elif (CASE == 35)

// A parameter-group field is a handle whose element type counts through the same rule as a
// buffer's, so the double field of the group's content applies to the entry point.
struct DInner
{
    double v;
//GROUPB:  ^ see using of 'double'
};

struct GroupGlobals
{
    ConstantBuffer<DInner> inner;
    RWStructuredBuffer<float> output;
};

ParameterBlock<GroupGlobals> groupGlobals;

[numthreads(1, 1, 1)]
void computeMain()
/*GROUPB:
     ^^^^^^^^^^^ unavailable features in entry point
*/
{
    groupGlobals.output[0] = 1.0f;
}

#elif (CASE == 36)

//CONFDERIVED: dependencies not compatible on target
//CONFDERIVED: see using of 'double'
// Conforming to the derived interface reaches each implementation both through the nested
// table and through the base's resolution; each note appears once.
interface IBaseD
{
    float get();
}

interface IDerivedD : IBaseD
{
}

struct SDerivedD : IDerivedD
{
    float get() { return (float)(1.0LF); }
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 1.0f;
}

#elif (CASE == 37)

//QUALGATED: unavailable features in entry point
//QUALGATED: see using of 'QGated'
// A gated struct named only as a qualifier still reports its own requirement: naming the type
// names its declared set everywhere.
[require(hlsl)]
struct QGated
{
    static float one() { return 1.0; }
};

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = QGated.one();
}

#endif
