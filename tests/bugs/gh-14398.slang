// Regression test for https://github.com/shader-slang/slang/issues/14398
//
// The core module declares `vector * scalar`, `scalar * vector` and the matrix equivalents as one
// instruction with a scalar operand and a vector operand. The C++ and CUDA preludes only define
// the operators for two operands of the same type, so `simplifyForEmit` splats the scalar.
//
// A module-scope `static const` initializer is a tree of module-scope instructions with constant
// operands, and constant folding turns it into constant data, so the emitted initializers are
// constants and no splat remains in them. The runtime case at the end of `computeMain` keeps the
// emission-time splat covered: its scalar operand is a loaded value, which no pass can fold.

//TEST:COMPARE_COMPUTE(targets=all-glsl, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=CUDA): -target cuda -line-directive-mode none -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CPP): -target cpp -line-directive-mode none -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=PTX): -target ptx -entry computeMain -stage compute

// The module-scope initializers fold to constant data; the folded values are emitted inline.
// CUDA: = 4.0f;
// CPP: = 4.0f;

// The runtime cases keep the emission-time splat: a loaded value cannot fold, so the scalar
// operand is splatted to the type of the other operand, exactly as the initializers used to be.
// CUDA: make_float3 (2.0f)
// CUDA: make_float3 (3.0f)
// CUDA: * makeMatrix<float, 2, 2> (
// CPP: (Vector<float, 3> )2.0f
// CPP: (Vector<float, 3> )3.0f
// CPP: Matrix<float, 2, 2> (loaded_0, loaded_0, loaded_0, loaded_0)

// NVRTC accepts the emitted CUDA source.
// PTX: .entry computeMain

// A vector times a scalar.
static const float3 kVectorTimesScalar = float3(1.0, 2.0, 3.0) * 2.0;
// A scalar times a vector, and a scalar operand inside an array element.
static const float3 kScalarTimesVector = 3.0 * float3(1.0, 2.0, 3.0);
static const float3 kArray[2] = {float3(1.0, 2.0, 3.0) * 2.0, float3(4.0) + 1.0};
// A matrix times a scalar.
static const float2x2 kMatrix = float2x2(1, 2, 3, 4) * 2.0;
// A comparison has a `bool` vector as its result, but still splats the scalar.
static const bool2 kCompare = float2(1.0, 2.0) < 1.5;
// A shift splats the scalar to a vector of its own type.
static const int3 kShift = 8 >> int3(1, 2, 3);

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    float loaded = outputBuffer[0];
    outputBuffer[0] = kVectorTimesScalar.y;
    outputBuffer[1] = kScalarTimesVector.z;
    outputBuffer[2] = kArray[0].z;
    outputBuffer[3] = kArray[1].x;
    outputBuffer[4] = kMatrix[1][1];
    outputBuffer[5] = kCompare.x ? 1.0 : 0.0;
    outputBuffer[6] = kCompare.y ? 1.0 : 0.0;
    outputBuffer[7] = float(kShift.y);

    // Loaded values cannot fold, so these keep the emission-time splat of a scalar operand,
    // in the operand orders the module declares the operators in.
    outputBuffer[8] = (float3(loaded) * 2.0).x;
    outputBuffer[8] = (3.0 * float3(loaded)).x;
    outputBuffer[8] = (float2x2(1.0, 2.0, 3.0, 4.0) * loaded)[0][0];
}

// CHECK: 4.0
// CHECK-NEXT: 9.0
// CHECK-NEXT: 6.0
// CHECK-NEXT: 5.0
// CHECK-NEXT: 8.0
// CHECK-NEXT: 1.0
// CHECK-NEXT: 0.0
// CHECK-NEXT: 2.0
// CHECK-NEXT: 0.0
