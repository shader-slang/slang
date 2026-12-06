// A module can declare its compute entry point inside a namespace. Another module imports it and
// calls it as an ordinary helper; the callee keeps its `uniform` pointer and scalar parameters.
// The module name stays implicit (derived from the file name) and the entry needs no `public`:
// imports resolve without them, so this file keeps that spelling under test.
namespace M
{
[shader("compute")]
[numthreads(64, 1, 1)]
void e(uniform uint* p, uniform uint n, uint3 tid: SV_DispatchThreadID)
{
    if (tid.x < n)
        p[tid.x] = tid.x * 3u;
}
}
