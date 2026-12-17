//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-stage compute -entry main -target hlsl

// A floating-point argument of a user-defined attribute reflects its value only when it is a
// literal; the front end does not evaluate floating-point math, because the result may vary
// across targets and hosts (issue #13952). An argument that reports an error of its own, such
// as a division by zero, keeps that error alone.

[__AttributeUsage(_AttributeTargets.Function)]
struct floatProbeAttribute
{
    int index;
    float value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct halfProbeAttribute
{
    int index;
    half value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct doubleProbeAttribute
{
    int index;
    double value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct vectorProbeAttribute
{
    float2 value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct matrixProbeAttribute
{
    float2x2 value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct pairProbeAttribute
{
    float first;
    float second;
};

typedef float MyFloat;

[__AttributeUsage(_AttributeTargets.Function)]
struct myProbeAttribute
{
    MyFloat value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct myVectorProbeAttribute
{
    vector<MyFloat, 2> value;
};

[__AttributeUsage(_AttributeTargets.Var)]
struct varProbeAttribute
{
    float value;
};

struct Foo
{
    int x;
};

// A vector of a non-scalar element type is not a floating-point parameter: a non-literal
// argument reports no error here.
[__AttributeUsage(_AttributeTargets.Function)]
struct vecStructProbeAttribute
{
    vector<Foo, 2> value;
};

// A differential pair holds a primal and a derivative as two whole values, so the scalar
// query does not apply and it is not a floating-point parameter: an argument of the
// parameter's type reports no error.
[__AttributeUsage(_AttributeTargets.Function)]
struct diffPairProbeAttribute
{
    DifferentialPair<float> value;
};

// A cooperative vector is not an arithmetic type at all, so it is not a floating-point
// parameter either: an argument of the parameter's type reports no error.
[__AttributeUsage(_AttributeTargets.Function)]
struct coopProbeAttribute
{
    CoopVec<float, 4> value;
};

struct DPtrFloat : IDifferentiablePtrType
{
    typealias Differential = DPtrFloat;
    float* ptr;
};

// A differential pointer pair is an arithmetic type with no scalar element type to answer
// for, so it is not a floating-point parameter; the float parameter beside it proves the
// check ran for this attribute.
[__AttributeUsage(_AttributeTargets.Function)]
struct ptrPairProbeAttribute
{
    DifferentialPtrPair<DPtrFloat> value;
    float probe;
};

// An omitted argument takes the parameter's default value.
[__AttributeUsage(_AttributeTargets.Function)]
struct defaultedProbeAttribute
{
    float v = 1.0 / 2.0;
//CHECK:          ^ attribute floating-point argument must be a literal
//CHECK:          ^ argument 0 of attribute 'defaultedProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
};

static const float FLOAT_VALUE = 1.5;
static const int INT_VALUE = 6;
RWStructuredBuffer<float> outputBuffer;
static float NON_CONST_VALUE = 1.0;
static const Foo F = Foo(1);

static const float CIRCULAR_A = CIRCULAR_B;
static const float CIRCULAR_B = CIRCULAR_A;

// The check applies to every attribute target; this one is on a global variable.
[varProbe(FLOAT_VALUE)]
//CHECK:  ^^^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK:  ^^^^^^^^^^^ argument 0 of attribute 'varProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
static float gProbeVar = 0.0;

// Arithmetic needs floating-point evaluation.
[floatProbe(0, 1.0 / 2.0)]
//CHECK:           ^ attribute floating-point argument must be a literal
//CHECK:           ^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A referenced constant has no value until the target evaluates it.
[floatProbe(1, FLOAT_VALUE)]
//CHECK:       ^^^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK:       ^^^^^^^^^^^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A referenced integer constant converts to the parameter type, and the conversion is
// floating-point math too.
[floatProbe(2, INT_VALUE)]
//CHECK:       ^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK:       ^^^^^^^^^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// Negation is floating-point math, even on a literal.
[floatProbe(3, -(1.5))]
//CHECK:       ^ attribute floating-point argument must be a literal
//CHECK:       ^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// An explicit conversion is floating-point math.
[floatProbe(4, float(2))]
//CHECK:            ^ attribute floating-point argument must be a literal
//CHECK:            ^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A `float` literal converted to a `double` parameter no longer reads as a literal.
[doubleProbe(5, 0.25)]
//CHECK:        ^^^^ attribute floating-point argument must be a literal
//CHECK:        ^^^^ argument 1 of attribute 'doubleProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A `float` literal converted to a `half` parameter no longer reads as a literal either; the
// conversion warns on its own.
[halfProbe(6, 0.5)]
//CHECK:      ^^^ implicit conversion not recommended
//CHECK:      ^^^ implicit conversion from 'float' to 'half' is not recommended
//CHECK:      ^^^ attribute floating-point argument must be a literal
//CHECK:      ^^^ argument 1 of attribute 'halfProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A vector parameter needs the same evaluation to produce its components.
[vectorProbe(1.0 / 2.0)]
//CHECK:         ^ attribute floating-point argument must be a literal
//CHECK:         ^ argument 0 of attribute 'vectorProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// The splat coercion wraps the scalar in a cast around a floating-point literal, which is
// not one of the shapes the reader reads; a cast around an integer literal is (the
// reflection test pins `[vectorProbe(1)]`).
[matrixProbe(1.0)]
//CHECK:     ^^^ attribute floating-point argument must be a literal
//CHECK:     ^^^ argument 0 of attribute 'matrixProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// Each argument of a multi-parameter attribute reports on its own.
[pairProbe(NON_CONST_VALUE, 2.0 * 3.0)]
//CHECK:   ^^^^^^^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK:   ^^^^^^^^^^^^^^^ argument 0 of attribute 'pairProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
//CHECK:                        ^ attribute floating-point argument must be a literal
//CHECK:                        ^ argument 1 of attribute 'pairProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A division by zero reports its own error, without the literal requirement stacked on top.
[halfProbe(10, 1 / 0)]
//CHECK:         ^ divide by zero
//CHECK:         ^ implicit conversion not recommended
//CHECK:         ^ implicit conversion from 'int' to 'half' is not recommended
// A reference to a constant that never evaluates is still not a literal.
[floatProbe(11, CIRCULAR_A)]
//CHECK:        ^^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK:        ^^^^^^^^^^ argument 1 of attribute 'floatProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A `float` literal splat into a vector parameter is wrapped in a cast around a floating-point
// literal, which the reader does not read.
[vectorProbe(1.0)]
//CHECK:     ^^^ attribute floating-point argument must be a literal
//CHECK:     ^^^ argument 0 of attribute 'vectorProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A constructor call is not a literal shape, whatever its arguments are.
[vectorProbe(float2(1.0, 2.0))]
//CHECK:           ^ attribute floating-point argument must be a literal
//CHECK:           ^ argument 0 of attribute 'vectorProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
// A typedef of the parameter type does not hide the floating-point parameter from the check.
[myProbe(FLOAT_VALUE)]
//CHECK: ^^^^^^^^^^^ attribute floating-point argument must be a literal
//CHECK: ^^^^^^^^^^^ argument 0 of attribute 'myProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
[myVectorProbe(1.0)]
//CHECK:       ^^^ attribute floating-point argument must be a literal
//CHECK:       ^^^ argument 0 of attribute 'myVectorProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
[vecStructProbe(F)]
// A non-literal default value is reported at the default expression, inside the attribute
// struct declaration.
[defaultedProbe]
// Accepted shapes: a floating-point literal of the parameter's own precision, and an
// integer literal.
[floatProbe(7, 1.5)]
[halfProbe(8, 0.5h)]
[doubleProbe(9, 0.25l)]
// An integer-literal splat is the one vector or matrix shape that reflects.
[vectorProbe(1)]
[matrixProbe(1)]
// Parameter types that are not floating-point at all: their arguments are exempt from the
// check, not accepted shapes. A differential pair argument of the parameter's type reports
// no error.
[diffPairProbe(DifferentialPair<float>(1.0, 2.0))]
// The argument deliberately contains floating-point arithmetic, which errors for a `float`
// parameter: it proves the gate is skipped for the parameter type, not satisfied by the
// argument.
[coopProbe(CoopVec<float, 4>(1.0 / 2.0))]
// A differential pointer pair is exempt like the pair; the float parameter beside it
// proves the check ran for this attribute.
[ptrPairProbe(DifferentialPtrPair<DPtrFloat>({&outputBuffer[0]}, {&outputBuffer[1]}), 1.0 / 2.0)]
//CHECK:                                                                                  ^ attribute floating-point argument must be a literal
//CHECK:                                                                                  ^ argument 1 of attribute 'ptrPairProbe' must be an integer literal to be reflectable; for a scalar parameter, a floating-point literal of the parameter's own precision is also reflectable (`h` for half, `l` for double); the front end does not evaluate floating-point math, because the result may vary across targets and hosts
[numthreads(1, 1, 1)]
void main()
{
}
