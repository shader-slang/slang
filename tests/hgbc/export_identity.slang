//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main
//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main -obfuscate

module export_identity;

public interface IItem {}

export public struct Item : IItem
{
    public float value;
}

public class Row<each Child : IItem> {}

[host]
public float main(Item item)
{
    let row = new Row<Item>();
    return item.value;
}

// A host looks up Item by its export name. The VM also needs the declaring module to
// distinguish it from an independent Item, including in Row's type and witness packs.
// CHECK-DAG: [[NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit 4 "Item"
// CHECK-DAG: [[ID:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_ST15export_identity4Item"
// CHECK-DAG: [[ROW_ID:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1{{[^"]*}}3Row{{[^"]*}}_ST15export_identity4Item{{[^"]*}}_SW15export_identity4Item15export_identity5IItem{{[^"]*}}"
// CHECK-DAG: OpExport Type [[NAME]] [[ITEM:%[A-Za-z0-9_]+]]
// CHECK-DAG: OpDecorate TypeMangledName [[ITEM]] [[ID]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[ROW_ID]]
