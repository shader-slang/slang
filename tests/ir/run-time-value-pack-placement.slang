//TEST:SIMPLE(filecheck=CHECK):-no-codegen -dump-ir

// A run-time value pack is an ordinary instruction of the block that computes it, even when
// every element is a constant. The arguments of the `printf` below make such a pack, and the
// lowered IR has it in `report`, right before the `Printf` that takes it. A hoistable
// instruction with constant operands would sit at module scope instead, before the function.

void report()
{
    printf("%d %d", 1, 2);
}

// CHECK-NOT: makeValuePack
// CHECK-LABEL: func %report
// CHECK: let %[[PACK:[0-9a-zA-Z_]+]] : TypePack(Int, Int) = makeValuePack(1 : Int, 2 : Int)
// CHECK-NEXT: Printf("%d %d", %[[PACK]])
