// patch-constant-func-not-found.slang

// A `[patchconstantfunc]` name that does not resolve is reported once, as E31006
// at the attribute, not also as an entry-point lookup failure (E38000) or an
// empty "undefined identifier" (E30015).

//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-target hlsl -entry hullMain -stage hull

// CHECK-NOT: E30015
// CHECK-NOT: E38000
// CHECK: error[E31006]: function not found for attribute
// CHECK: Could not find function 'constnts' for attribute 'patchconstantfunc'
// CHECK-NOT: E31006
// CHECK-NOT: E30015
// CHECK-NOT: E38000

// A name that is more than an identifier keeps the lookup's errors, followed by E31006.

//TEST:SIMPLE(filecheck=EXPR,exit-code=2):-target hlsl -entry hullExprMain -stage hull

// EXPR-NOT: E38000
// EXPR: error[E30015]: undefined identifier
// EXPR: error[E31006]: function not found for attribute
// EXPR-NOT: E31006
// EXPR-NOT: E38000

struct HullOutput
{
    float2 position;
};

struct PatchOutput
{
    float edgeFactors[4] : SV_TessFactor;
    float insideFactors[2] : SV_InsideTessFactor;
};

[domain("quad")]
[partitioning("integer")]
[outputtopology("triangle_ccw")]
[outputcontrolpoints(4)]
[patchconstantfunc("constnts")]
HullOutput hullMain()
{
    HullOutput result;
    result.position = 1;
    return result;
}

PatchOutput constants()
{
    PatchOutput result = {};
    return result;
}

[domain("quad")]
[partitioning("integer")]
[outputtopology("triangle_ccw")]
[outputcontrolpoints(4)]
[patchconstantfunc("constants<MissingType>")]
HullOutput hullExprMain()
{
    HullOutput result;
    result.position = 1;
    return result;
}
