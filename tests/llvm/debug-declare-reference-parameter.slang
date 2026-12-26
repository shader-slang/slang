//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -g3 -O0 -validate-ir

// Tests that the debug variable of an inlined reference parameter is declared at the caller's
// stack variable it refers to, so the debugger reads it from that storage instead of tracking
// its values.

[noinline]
void bump(inout int x, out int y)
{
    x = x * 2 + 1;
    y = x + 3;
}

[ForceInline]
void bumpInlined(inout int z)
{
    z = z + 5;
}

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    int v = argc;
    int w;
    bump(v, w);
    bumpInlined(v);
    return v + w;
}

// `v` stays on the stack because its address is passed to `bump`, so the inlined `z` is declared
// at the same stack variable.
// CHECK: define i32 @main
// CHECK: #dbg_declare(ptr [[V:%[A-Za-z0-9_]+]], [[V_VAR:![0-9]+]],
// CHECK: #dbg_declare(ptr [[V]], [[Z_VAR:![0-9]+]],
// CHECK-NOT: #dbg_value({{.*}}, [[Z_VAR]],
// CHECK: [[Z_VAR]] = !DILocalVariable(name: "z"
