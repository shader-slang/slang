//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target metal -entry meshMain

struct VsOutput {
  float4 pos : SV_Position;
};

[shader("mesh")]
[numthreads(1, 1, 1)]
[outputtopology("triangle")]
void meshMain(out vertices VsOutput verts[3], out indices uint3 tris[1])
{
  SetMeshOutputCounts(3, 1);

  // Output vertices
  for (uint i = 0; i < 3; i++) {
    verts[i].pos = float4(0.0);
//CHECK:         ^ mesh output must be assigned as a whole struct
//CHECK:         ^ whole struct must be assigned to mesh output at once for Metal target; write the members into a local variable of the element type and assign that variable to the mesh output element instead.
  }

  // Output indices
  tris[0] = uint3(0, 1, 2);
}
