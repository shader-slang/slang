// Each constant shares dependencies with the previous two. All evaluate to 1.
// Without caching shared expressions, this short chain takes exponential work.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

export extern static const int E0 = 1;
export extern static const int E1 = 1;
export extern static const int E2 = E1 * E0;
export extern static const int E3 = E2 * E1;
export extern static const int E4 = E3 * E2;
export extern static const int E5 = E4 * E3;
export extern static const int E6 = E5 * E4;
export extern static const int E7 = E6 * E5;
export extern static const int E8 = E7 * E6;
export extern static const int E9 = E8 * E7;
export extern static const int E10 = E9 * E8;
export extern static const int E11 = E10 * E9;
export extern static const int E12 = E11 * E10;
export extern static const int E13 = E12 * E11;
export extern static const int E14 = E13 * E12;
export extern static const int E15 = E14 * E13;
export extern static const int E16 = E15 * E14;
export extern static const int E17 = E16 * E15;
export extern static const int E18 = E17 * E16;
export extern static const int E19 = E18 * E17;
export extern static const int E20 = E19 * E18;
export extern static const int E21 = E20 * E19;
export extern static const int E22 = E21 * E20;
export extern static const int E23 = E22 * E21;
export extern static const int E24 = E23 * E22;
export extern static const int E25 = E24 * E23;
export extern static const int E26 = E25 * E24;
export extern static const int E27 = E26 * E25;
export extern static const int E28 = E27 * E26;
export extern static const int E29 = E28 * E27;
export extern static const int E30 = E29 * E28;
export extern static const int E31 = E30 * E29;
export extern static const int E32 = E31 * E30;
export extern static const int E33 = E32 * E31;
export extern static const int E34 = E33 * E32;
export extern static const int E35 = E34 * E33;
export extern static const int E36 = E35 * E34;
export extern static const int E37 = E36 * E35;
export extern static const int E38 = E37 * E36;
export extern static const int E39 = E38 * E37;
export extern static const int E40 = E39 * E38;
export extern static const int E41 = E40 * E39;
export extern static const int E42 = E41 * E40;
export extern static const int E43 = E42 * E41;
export extern static const int E44 = E43 * E42;
export extern static const int E45 = E44 * E43;
export extern static const int E46 = E45 * E44;
export extern static const int E47 = E46 * E45;
export extern static const int E48 = E47 * E46;

[[vk::binding(E48 + 1, E47 * E46)]]
RWStructuredBuffer<uint> result;

// CHECK: OpName %[[RESULT:[A-Za-z_][A-Za-z_0-9]*]] "result"
// CHECK: OpDecorate %[[RESULT]] Binding 2
// CHECK: OpDecorate %[[RESULT]] DescriptorSet 1

[shader("compute")]
[numthreads(E48, 1, 1)]
void main()
{
    result[0] = 1;
}
