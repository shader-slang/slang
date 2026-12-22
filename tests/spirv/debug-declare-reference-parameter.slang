//TEST:SIMPLE(filecheck=CHECK): -target spirv -g2 -O0 -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=BACKING): -target spirv -g2 -O0 -entry computeMain -stage compute

// Tests that the debug variable of a reference parameter (`inout`, `out`, `__ref`, `__constref`)
// is declared at the storage the parameter refers to, with an OpDebugDeclare whose variable is the
// OpFunctionParameter, or, once the call is inlined, the caller's variable. A declared variable
// needs no backing variable and no DebugValue updates. When the storage is a part of a variable,
// such as a field or an element, OpDebugDeclare cannot name it, because its Indexes select a part
// of the debug variable and not a part of the storage. The variable then keeps its backing
// variable and DebugValue updates, which start with the value the storage holds on entry.

RWStructuredBuffer<float> gOut;

struct Pair
{
    float a;
    float4 b;
}

[noinline]
void bump(inout float x, out float y)
{
    x = x * 2.0f + 1.0f;
    y = x + 3.0f;
}

[ForceInline]
void bumpInlined(inout float z)
{
    z = z + 5.0f;
}

[ForceInline]
void bumpComponent(inout float4 q)
{
    q.y = q.x + 1.0f;
}

[ForceInline]
void bumpDynamic(inout float d)
{
    d = d * 3.0f;
}

[ForceInline]
float readDynamic(__ref float e)
{
    return e * 2.0f;
}

[noinline]
void readPair(__ref Pair p, __constref float r)
{
    p.a = p.b.x + r;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    float v = gOut[tid.x];
    float w;
    bump(v, w);
    bumpInlined(v);
    Pair s = { 1.0f, float4(v) };
    bumpComponent(s.b);
    float arr[4] = { 1, 2, 3, 4 };
    bumpDynamic(arr[tid.x & 3]);
    float t = readDynamic(arr[(tid.x + 1) & 3]);
    readPair(s, w);
    gOut[tid.x] = v + w + s.a + s.b.y + arr[1] + t;
}

// CHECK-DAG: [[X_STR:%[0-9]+]] = OpString "x"
// CHECK-DAG: [[Y_STR:%[0-9]+]] = OpString "y"
// CHECK-DAG: [[Z_STR:%[0-9]+]] = OpString "z"
// CHECK-DAG: [[Q_STR:%[0-9]+]] = OpString "q"
// CHECK-DAG: [[D_STR:%[0-9]+]] = OpString "d"
// CHECK-DAG: [[E_STR:%[0-9]+]] = OpString "e"
// CHECK-DAG: [[P_STR:%[0-9]+]] = OpString "p"
// CHECK-DAG: [[R_STR:%[0-9]+]] = OpString "r"
// CHECK-DAG: [[X:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[X_STR]]
// CHECK-DAG: [[Y:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[Y_STR]]
// CHECK-DAG: [[Z:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[Z_STR]]
// CHECK-DAG: [[Q:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[Q_STR]]
// CHECK-DAG: [[D:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[D_STR]]
// CHECK-DAG: [[E:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[E_STR]]
// CHECK-DAG: [[P:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[P_STR]]
// CHECK-DAG: [[R:%[A-Za-z0-9_]+]] = OpExtInst %void {{%[0-9]+}} DebugLocalVariable [[R_STR]]

// CHECK: %computeMain = OpFunction
// CHECK: OpFunctionCall %void %bump [[V:%[A-Za-z0-9_]+]] [[W:%[A-Za-z0-9_]+]]{{$}}

// The inlined `z` lives in `v`, which stays in memory because its address is passed to `bump`.
// CHECK: DebugDeclare [[Z]] [[V]] {{%[0-9]+$}}
// CHECK-NOT: DebugValue [[Z]] {{%}}

// The inlined `q` lives in the `b` field of `s`, so it is described by its values. The write to
// `q.y` updates one component of `q`.
// CHECK: DebugDeclare [[Q]] %_dbgvar_q {{%[0-9]+$}}
// CHECK: DebugValue [[Q]] {{%[0-9]+}} {{%[0-9]+$}}
// CHECK: DebugValue [[Q]] {{%[0-9]+}} {{%[0-9]+}} %int_1{{$}}

// The inlined `d` lives in a dynamically indexed element, so it is described by its values.
// CHECK: DebugDeclare [[D]] %_dbgvar_d {{%[0-9]+$}}
// CHECK: DebugValue [[D]] {{%}}

// The inlined `e` is never written through, so the value on entry is its only description.
// CHECK: DebugDeclare [[E]] %_dbgvar_e {{%[0-9]+$}}
// CHECK: DebugValue [[E]] {{%[0-9]+}} {{%[0-9]+$}}

// CHECK: DebugDeclare [[R]] [[W]] {{%[0-9]+$}}
// CHECK: DebugDeclare [[P]] {{%[A-Za-z0-9_]+}} {{%[0-9]+$}}

// CHECK: %bump = OpFunction
// CHECK: [[X_PARAM:%[A-Za-z0-9_]+]] = OpFunctionParameter
// CHECK: [[Y_PARAM:%[A-Za-z0-9_]+]] = OpFunctionParameter
// CHECK-DAG: DebugDeclare [[Y]] [[Y_PARAM]] {{%[0-9]+$}}
// CHECK-DAG: DebugDeclare [[X]] [[X_PARAM]] {{%[0-9]+$}}
// CHECK-NOT: DebugValue [[X]] {{%}}
// CHECK: OpFunctionEnd

// Only `q`, `d`, and `e`, which live in a part of a variable, get backing variables.
// BACKING-NOT: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_{{[xyzpr]}}"
// BACKING: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_q"
// BACKING-NOT: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_{{[xyzpr]}}"
// BACKING: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_d"
// BACKING-NOT: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_{{[xyzpr]}}"
// BACKING: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_e"
// BACKING-NOT: OpName {{%[A-Za-z0-9_]+}} "_dbgvar_{{[xyzpr]}}"
