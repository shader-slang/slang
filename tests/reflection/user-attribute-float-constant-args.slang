// user-attribute-float-constant-args.slang

// Tests that a user-defined attribute reflects the value of a literal floating-point argument:
// a floating-point literal passed to a parameter of the same precision, and an integer literal
// coerced to a floating-point parameter type (issue #13952).

//TEST:REFLECTION(filecheck=CHECK):-stage compute -entry main -target hlsl -no-codegen

[__AttributeUsage(_AttributeTargets.Function)]
struct floatProbeAttribute
{
    int index;
    float value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct intProbeAttribute
{
    int index;
    int value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct doubleProbeAttribute
{
    int index;
    double value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct halfProbeAttribute
{
    int index;
    half value;
};

[__AttributeUsage(_AttributeTargets.Function)]
struct vectorProbeAttribute
{
    float2 value;
};

static const int INT_VALUE = 6;

// CHECK: "name": "floatProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}0,{{$}}
// CHECK-NEXT: {{^ *}}1.500000{{$}}
[floatProbe(0, 1.5)]
// An integer literal coerced to a floating-point parameter reflects through the literal
// fallback of `getArgumentValueFloat`.
// CHECK: "name": "floatProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}1,{{$}}
// CHECK-NEXT: {{^ *}}2.000000{{$}}
[floatProbe(1, 2)]
// Integer parameters keep folding to `intArgVals`.
// CHECK: "name": "intProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}2,{{$}}
// CHECK-NEXT: {{^ *}}3{{$}}
[intProbe(2, INT_VALUE / 2)]
// CHECK: "name": "doubleProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}3,{{$}}
// CHECK-NEXT: {{^ *}}0.250000{{$}}
[doubleProbe(3, 0.25l)]
// CHECK: "name": "halfProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}4,{{$}}
// CHECK-NEXT: {{^ *}}0.500000{{$}}
[halfProbe(4, 0.5h)]
// A prefix `-` on a bare literal folds into the literal in the parser, so it stays a
// literal; the unary-minus operator on a parenthesized expression needs floating-point
// evaluation and is reported instead.
// CHECK: "name": "floatProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}5,{{$}}
// CHECK-NEXT: {{^ *}}-1.500000{{$}}
[floatProbe(5, -1.5)]
// CHECK: "name": "vectorProbe"
// CHECK-NEXT: "arguments": [
// CHECK-NEXT: {{^ *}}1.000000{{$}}
[vectorProbe(1)]
[numthreads(1, 1, 1)]
void main()
{
}
