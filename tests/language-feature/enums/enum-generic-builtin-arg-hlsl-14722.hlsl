// In the HLSL dialect with unscoped enums, an enum converts implicitly to any
// builtin scalar its tag type can reach (e.g. `float f = Color.Green;`, via
// enum -> int tag -> float). Generic argument inference accepts the same
// calls (shader-slang/slang#14722): the tag type is nominated for a built-in
// interface constraint, and argument coercion walks the same two-round
// conversion. Both sites below must end up at `float` through that conversion:
// the initializer's target type (`float f = Color.Green;`) and the call's
// inferred parameter type (`myFunc(Color.Red)`).

//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage fragment -unscoped-enum

// Positive (emitted value): the emitted HLSL shows both operands coerced to
// the tag type's destination: `2.0f` for the direct implicit conversion and
// `myFunc_0(1.0f)` for the inferred `T = float` parameter.
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry main -stage fragment -unscoped-enum

enum Color { Red = 1, Green = 2, Blue = 4 };

T myFunc< T : __BuiltinFloatingPointType >( T value) { return value; }

float4 main() : SV_Target
{
    float f = Color.Green;
    float g = myFunc(Color.Red);
    return float4(f + g, 0.0f, 0.0f, 1.0f);
}

// CHECK: OpEntryPoint

//HLSL: 2.0f + myFunc_0(1.0f)
