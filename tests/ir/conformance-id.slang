//TEST:SIMPLE(filecheck=CHECK): -no-codegen -dump-ir

// Test that a source-level [__ConformanceID(...)] attribute pins the
// SequentialIDDecoration on that conformance's witness table, using the same
// representation the API/CLI conformance-ID override path produces. An integer
// argument and an enum-typed argument both fold to the decorated value.

enum Tag
{
    A = 2
}

interface IFoo
{
    int f();
}

struct S : [__ConformanceID(7)] IFoo
{
    int f() { return 1; }
}

struct T : [__ConformanceID(Tag.A)] IFoo
{
    int f() { return 2; }
}

[shader("compute")]
void k(uint3 tid : SV_DispatchThreadID)
{
}

// CHECK: [SequentialIDDecoration(7 : UInt)]
// CHECK-NEXT: [export
// CHECK-NEXT: witness_table {{.*}} : witness_table_t(%IFoo)(%S)
// CHECK: [SequentialIDDecoration(2 : UInt)]
// CHECK-NEXT: [export
// CHECK-NEXT: witness_table {{.*}} : witness_table_t(%IFoo)(%T)
