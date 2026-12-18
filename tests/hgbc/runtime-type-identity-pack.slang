//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// A specialization whose arguments include a type, value or witness pack keeps a runtime identity.
// Specialization encodes the arguments before tuple lowering changes their representation.
// An unresolved empty pack can crash type legalization, while a non-empty pack can leave the
// specialized type without a TypeMangledName.

public struct ValuePackType<let Head : int, let each Tail : int>
{
    public int value;
}

public struct TypePackType<Head, each Tail>
{
    public int value;
}

interface IChild {}
struct Tile : IChild {}
class Row<each Child : IChild> {}

[host]
public int main(
    ValuePackType<1> emptyValuePack,
    ValuePackType<1, 2, 3> nonEmptyValuePack,
    TypePackType<int> emptyTypePack,
    TypePackType<int, float, bool> nonEmptyTypePack)
{
    // Each row has both a type pack and the matching pack of IChild witnesses.
    let empty = new Row<>();
    let single = new Row<Tile>();
    return emptyValuePack.value + nonEmptyValuePack.value + emptyTypePack.value +
           nonEmptyTypePack.value;
}

// The number before the colon is the pack length. Each Row identity ends with two packs
// of the same length. The second one encodes the witnesses for the first.
// CHECK-DAG: [[EMPTY_VALUE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}13ValuePackTypeg2viVPTVpiG2[O{{[0-9]+}}[O{{[0-9]+}}[0:]I1;0:]O{{[0-9]+}}[0:]]"
// CHECK-DAG: [[VALUE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}13ValuePackTypeg2viVPTVpiG2[O{{[0-9]+}}[O{{[0-9]+}}[0:]I1;0:]O{{[0-9]+}}[2:{{[^"]*}}]]"
// CHECK-DAG: [[EMPTY_TYPE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}12TypePackTypeg2TTPG2[O{{[0-9]+}}[0:]O{{[0-9]+}}[0:]]"
// CHECK-DAG: [[TYPE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}12TypePackTypeg2TTPG2[O{{[0-9]+}}[0:]O{{[0-9]+}}[2:{{[^"]*}}]]"
// CHECK-DAG: [[EMPTY_ROW:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[^"]*}}3Rowg{{[^"]*}}G2[O{{[0-9]+}}[0:]O{{[0-9]+}}[0:]]"
// CHECK-DAG: [[SINGLE_ROW:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[^"]*}}3Rowg{{[^"]*}}G2[O{{[0-9]+}}[1:{{[^"]*}}]O{{[0-9]+}}[1:{{[^"]*}}]]"
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[EMPTY_VALUE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[VALUE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[EMPTY_TYPE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[TYPE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[EMPTY_ROW]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[SINGLE_ROW]]
