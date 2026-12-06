// The native `determinant` intrinsics only accept single-precision matrices, so a
// `double` matrix is computed with element-type arithmetic instead of being handed
// to a float-only native overload that would silently narrow the matrix to `float`
// and widen the result back to `double`.

//TEST:SIMPLE(filecheck=CHECK_DOUBLE):-target hlsl -profile cs_6_0 -entry computeDouble -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_FLOAT):-target hlsl -profile cs_6_0 -entry computeFloat -line-directive-mode none

StructuredBuffer<double> inputs;
RWStructuredBuffer<double> outputs;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeDouble()
{
    double x = inputs[0];
    double3x3 m = double3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    outputs[0] = determinant(m);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeFloat()
{
    float x = 1.0f;
    float3x3 m = float3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    outputs[0] = double(determinant(m));
}

// A diagonal matrix with `1 + 2^-30` on the diagonal has that exact value as its
// determinant, so the comparison below only succeeds if the whole expansion runs in
// double precision: a detour through `float` rounds the result to `1.0`.
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK_CPU):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    double x = 1.0l + 1.0l / 1073741824.0l; // 1 + 2^-30
    double3x3 m = double3x3(x, 0, 0, 0, 1, 0, 0, 0, 1);
    double expected = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
                    - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
                    + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    outputBuffer[0] = int(determinant(m) == expected);
}

// The expanded arithmetic appears in the emitted HLSL for the double matrix, and the
// float-only native `determinant` call is absent from the computeDouble body.
// CHECK_DOUBLE: outputs_0
// CHECK_DOUBLE: {{.*\*.*-.*}}
// CHECK_DOUBLE: computeDouble
// CHECK_DOUBLE-NOT: determinant(

// The float matrix keeps the native intrinsic.
// CHECK_FLOAT: determinant(float3x3

// The double determinant agrees bit-for-bit with explicit double cofactor arithmetic.
// CHECK_CPU: type: int
// CHECK_CPU: {{^1$}}
