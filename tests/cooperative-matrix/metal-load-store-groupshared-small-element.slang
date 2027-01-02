//TEST:COMPARE_COMPUTE(targets=metal, filecheck-buffer=CHECK):-output-using-type -Xslang -DLAYOUT=RowMajor
//TEST:COMPARE_COMPUTE(targets=metal, filecheck-buffer=CHECK):-output-using-type -Xslang -DLAYOUT=ColumnMajor
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute -DLAYOUT=RowMajor
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute -DLAYOUT=ColumnMajor

// The `U[V]` and `Ptr<U>` overloads of the groupshared `Load` and `Store` take the stride in elements
// of the array, and `simdgroup_load` and `simdgroup_store` take it in elements of the matrix. Here the
// array element (`uint16_t`) is smaller than the matrix element (`float`): 24 array elements are 12
// matrix elements. The conversion must multiply before it divides: the quotient of the two sizes
// alone is 0, which would put all rows (row-major) or all columns (column-major) in the same place.
// Each layout has its own conversions, so the test runs with both layouts.

// All four groupshared `Load` and `Store` calls convert the stride. A round trip can hide a conversion
// that is missing from both of its calls, so the test also checks the emitted code.
// METAL-COUNT-4: * sizeof(ushort) / sizeof(float))

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0 4.0 5.0 6.0 7.0 8.0 9.0 10.0 11.0 12.0 13.0 14.0 15.0 16.0 17.0 18.0 19.0 20.0 21.0 22.0 23.0 24.0 25.0 26.0 27.0 28.0 29.0 30.0 31.0 32.0 33.0 34.0 35.0 36.0 37.0 38.0 39.0 40.0 41.0 42.0 43.0 44.0 45.0 46.0 47.0 48.0 49.0 50.0 51.0 52.0 53.0 54.0 55.0 56.0 57.0 58.0 59.0 60.0 61.0 62.0 63.0 64.0], stride=4, count=64):name=inputFloat
StructuredBuffer<float> inputFloat;

//TEST_INPUT:ubuffer(stride=4, count=64):out,name=outputArray
RWStructuredBuffer<float> outputArray;

//TEST_INPUT:ubuffer(stride=4, count=64):out,name=outputPointer
RWStructuredBuffer<float> outputPointer;

using namespace linalg;

typealias Mat = CoopMat<float, MemoryScope.Subgroup, 8, 8, CoopMatMatrixUse.MatrixAccumulator>;

groupshared uint16_t[512] gsShort;

[numthreads(32, 1, 1)]
[shader("compute")]
void computeMain()
{
    // Row r of the matrix holds the values 8r + 1 to 8r + 8
    let mat = coopMatLoad<float, MemoryScope.Subgroup, 8, 8, CoopMatMatrixUse.MatrixAccumulator, CoopMatMatrixLayout.RowMajor>(inputFloat, 0u, 8u);

    // 1. Round trip through the `U[V]` overloads
    mat.Store<CoopMatMatrixLayout.LAYOUT, uint16_t, 512>(gsShort, 0u, 24u);
    let fromArray = Mat.Load<CoopMatMatrixLayout.LAYOUT, uint16_t, 512>(gsShort, 0u, 24u);
    fromArray.Store<CoopMatMatrixLayout.RowMajor>(outputArray, 0u, 8u);

    // 2. Round trip through the `Ptr<U>` overloads, in the other half of the array
    Ptr<uint16_t, Access::ReadWrite, AddressSpace::GroupShared> pointer = __getAddress(gsShort[256]);
    mat.Store<CoopMatMatrixLayout.LAYOUT, uint16_t>(pointer, 24u);
    let fromPointer = Mat.Load<CoopMatMatrixLayout.LAYOUT, uint16_t>(pointer, 24u);
    fromPointer.Store<CoopMatMatrixLayout.RowMajor>(outputPointer, 0u, 8u);
}

// The first row, the first value of the other rows and the last value of each output
// CHECK: type: float
// CHECK-NEXT: {{^}}1.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}3.000000{{$}}
// CHECK-NEXT: {{^}}4.000000{{$}}
// CHECK-NEXT: {{^}}5.000000{{$}}
// CHECK-NEXT: {{^}}6.000000{{$}}
// CHECK-NEXT: {{^}}7.000000{{$}}
// CHECK-NEXT: {{^}}8.000000{{$}}
// CHECK: {{^}}9.000000{{$}}
// CHECK: {{^}}17.000000{{$}}
// CHECK: {{^}}25.000000{{$}}
// CHECK: {{^}}33.000000{{$}}
// CHECK: {{^}}41.000000{{$}}
// CHECK: {{^}}49.000000{{$}}
// CHECK: {{^}}57.000000{{$}}
// CHECK: {{^}}64.000000{{$}}
// CHECK: type: float
// CHECK-NEXT: {{^}}1.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}3.000000{{$}}
// CHECK-NEXT: {{^}}4.000000{{$}}
// CHECK-NEXT: {{^}}5.000000{{$}}
// CHECK-NEXT: {{^}}6.000000{{$}}
// CHECK-NEXT: {{^}}7.000000{{$}}
// CHECK-NEXT: {{^}}8.000000{{$}}
// CHECK: {{^}}9.000000{{$}}
// CHECK: {{^}}17.000000{{$}}
// CHECK: {{^}}25.000000{{$}}
// CHECK: {{^}}33.000000{{$}}
// CHECK: {{^}}41.000000{{$}}
// CHECK: {{^}}49.000000{{$}}
// CHECK: {{^}}57.000000{{$}}
// CHECK: {{^}}64.000000{{$}}
