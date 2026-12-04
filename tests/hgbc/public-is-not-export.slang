//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// Visibility and export are independent. `public` lets other Slang modules name a declaration,
// while only `export` makes a type, constructor or method part of the API that the host sees.

public struct Hidden
{
    public uint value;

    [host]
    public __init(uint initial) { value = initial; }

    [host]
    public uint get() { return value; }
}

export struct Shown
{
    uint value;

    [host]
    export __init(uint initial) { value = initial; }

    [host]
    export uint get() { return value; }

    [host]
    uint twice() { return value * 2; }
}

[host]
void main()
{
    print(Hidden(1).get() + Shown(2).get() + Shown(3).twice());
}

// CHECK-DAG: [[MAIN:%[A-Za-z0-9_]+]] : {{%[A-Za-z0-9_]+}} = OpStringLit 4 "main"
// CHECK-DAG: [[SHOWN:%[A-Za-z0-9_]+]] : {{%[A-Za-z0-9_]+}} = OpStringLit 5 "Shown"
// CHECK-DAG: [[INIT:%[A-Za-z0-9_]+]] : {{%[A-Za-z0-9_]+}} = OpStringLit 5 "$init"
// CHECK-DAG: [[GET:%[A-Za-z0-9_]+]] : {{%[A-Za-z0-9_]+}} = OpStringLit 3 "get"

// The entry point, the exported type and its two exported members are the whole host API:
// `Hidden` and its public members are absent, and so is `Shown.twice`, which has no `export`.
// CHECK: Section("EXPT")
// CHECK-NEXT: OpExport Function [[MAIN]]
// CHECK-NEXT: OpExport Constructor [[INIT]] {{%[A-Za-z0-9_]+}} [[SHOWN_TYPE:%[A-Za-z0-9_]+]]
// CHECK-NEXT: OpExport Method [[GET]] {{%[A-Za-z0-9_]+}} [[SHOWN_TYPE]]
// CHECK-NEXT: OpExport Type [[SHOWN]] [[SHOWN_TYPE]]
// CHECK-EMPTY:
// CHECK-NEXT: Section("META")
