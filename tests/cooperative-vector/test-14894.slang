//TEST:SIMPLE(filecheck=CHECK):-target hlsl -profile cs_6_10 -entry computeMain
//TEST:SIMPLE(filecheck=DXIL):-target dxil -profile cs_6_10 -entry computeMain

// CHECK-NOT: #include "dx/linalg.h"
// CHECK: #include <dx/linalg.h>
// CHECK-NOT: #include "dx/linalg.h"
// DXIL: result code = 0

ByteAddressBuffer matrix;
RWStructuredBuffer<float> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    CoopVec<half, 4> input = CoopVec<half, 4>(half(1.0));
    let output = coopVecMatMul<half, 4>(input, CoopVecComponentType.Float16, matrix, 0,
        CoopVecComponentType.Float16, CoopVecMatrixLayout.RowMajor, false, 8);
    for (int i = 0; i < 4; ++i)
        result[i] = float(output[i]);
}
