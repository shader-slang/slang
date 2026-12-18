//TEST:SIMPLE(filecheck=CHECK): -target hgbc -whole-program

// This library has only a host constructor. Compiling it must not require a free entry point.
export public class Material
{
    public float metallic;
    public let limit : uint = 24;
    private uint hidden;

    [host]
    export public __init(float initial)
    {
        metallic = initial;
        hidden = 0;
    }
}

// The private field has a storage slot but no host access decoration.
// CHECK-DAG: [[TYPE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 8 "Material"
// CHECK-DAG: [[METALLIC:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 8 "metallic"
// CHECK-DAG: [[LIMIT:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 5 "limit"
// CHECK-DAG: [[HIDDEN:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 6 "hidden"
// CHECK: Section("EXPT")
// CHECK-NEXT: {{.*}} = OpExport Constructor {{.*}} [[TYPE:%[A-Za-z0-9_]+]]
// CHECK-NEXT: {{.*}} = OpExport Type [[TYPE_NAME]] [[TYPE]]
// CHECK: Section("META")
// CHECK: OpDecorate WritableField [[TYPE]] [[METALLIC]]
// CHECK: OpDecorate ReadOnlyField [[TYPE]] [[LIMIT]]
// CHECK-NOT: OpDecorate {{.*}}Field [[TYPE]] [[HIDDEN]]
// CHECK: Section("TYPE")
// CHECK: [[TYPE]] = OpClassType [[METALLIC]] {{.*}} [[LIMIT]] {{.*}} [[HIDDEN]] {{.*}}
