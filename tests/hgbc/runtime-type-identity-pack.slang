//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// A specialization whose arguments include a type or value pack keeps a runtime identity. The pack
// arguments are encoded when specialization finishes, before tuple lowering turns each pack into a
// struct: an empty value pack used to crash type legalization, and a non-empty pack used to leave
// the specialized type without a TypeMangledName.

public struct ValuePackType<let Head : int, let each Tail : int>
{
    public int value;
}

public struct TypePackType<Head, each Tail>
{
    public int value;
}

[host]
public int main(
    ValuePackType<1> emptyValuePack,
    ValuePackType<1, 2, 3> nonEmptyValuePack,
    TypePackType<int> emptyTypePack,
    TypePackType<int, float, bool> nonEmptyTypePack)
{
    return emptyValuePack.value + nonEmptyValuePack.value + emptyTypePack.value +
           nonEmptyTypePack.value;
}

// Each specialization records its pack as the last argument group: `[0:]` is an empty pack, and
// `[2:...]` is a pack of two elements.
// CHECK-DAG: [[EMPTY_VALUE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}13ValuePackTypeg2viVPTVpiG2[O{{[0-9]+}}[O{{[0-9]+}}[0:]I1;0:]O{{[0-9]+}}[0:]]"
// CHECK-DAG: [[VALUE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}13ValuePackTypeg2viVPTVpiG2[O{{[0-9]+}}[O{{[0-9]+}}[0:]I1;0:]O{{[0-9]+}}[2:{{[^"]*}}]]"
// CHECK-DAG: [[EMPTY_TYPE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}12TypePackTypeg2TTPG2[O{{[0-9]+}}[0:]O{{[0-9]+}}[0:]]"
// CHECK-DAG: [[TYPE_NAME:%[A-Za-z0-9_]+]] : {{.*}} = OpStringLit {{[0-9]+}} "_SR1N{{[0-9]+}}:_ST{{[^"]*}}12TypePackTypeg2TTPG2[O{{[0-9]+}}[0:]O{{[0-9]+}}[2:{{[^"]*}}]]"
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[EMPTY_VALUE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[VALUE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[EMPTY_TYPE_NAME]]
// CHECK-DAG: OpDecorate TypeMangledName {{%[A-Za-z0-9_]+}} [[TYPE_NAME]]
