//TEST:SIMPLE(filecheck=CHECK): -target hgbc -whole-program

// The instance and static methods belong to the same class even though the static method
// has no receiver. The caller can discover both without executing a dispatch entry point.
export public class Material
{
    public float metallic;

    [host]
    export public __init(float initial) { metallic = initial; }

    [host]
    export public float shade(float light) { return metallic * light; }

    [host]
    export public static float scale(float light) { return light * 2.0; }
}

// CHECK-DAG: [[NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 8 "Material"
// CHECK-DAG: [[SHADE:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 5 "shade"
// CHECK-DAG: [[SCALE:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 5 "scale"
// CHECK: Section("EXPT")
// CHECK-DAG: OpExport Type [[NAME]] [[TYPE:%[A-Za-z0-9_]+]]
// CHECK-DAG: OpExport Method [[SHADE]] {{%[A-Za-z0-9_]+}} [[TYPE]]
// CHECK-DAG: OpExport StaticMethod [[SCALE]] {{%[A-Za-z0-9_]+}} [[TYPE]]
// CHECK: Section("META")
