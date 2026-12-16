// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=INVALID,exit-code=2): -target hlsl -entry computeMain -DCALL_HOST

// Passing Bound<Plane> to query requires its IScene conformance. Only the host implementation
// of checkQueries looks up IGeometry.checkQueries, so intersect must not pull in that default.
interface IGeometry
{
    [host]
    void checkQueries() {}

    uint intersect();
}

struct Plane : IGeometry
{
    uint intersect() { return 21; }
}

interface IScene
{
    // Leave this requirement unrestricted so the negative case tests the device linker.
    void checkQueries();
    uint intersect();
}

struct Bound<G : IGeometry> : IScene
{
    G geometry;

    [host]
    void checkQueries() { geometry.checkQueries(); }

    uint intersect() { return geometry.intersect(); }
}

uint query<S : IScene>(S scene)
{
#ifdef CALL_HOST
    scene.checkQueries();
#endif
    return scene.intersect();
}

RWStructuredBuffer<uint> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    let leaf = Bound<Plane>(Plane());
    output[0] = query(leaf);
}

// CHECK-NOT: checkQueries
// CHECK: computeMain
// CHECK-NOT: checkQueries
// INVALID: error[E45901]
// INVALID: host function 'Bound.checkQueries' is referenced by a device program
// INVALID-NOT: IGeometry.checkQueries
