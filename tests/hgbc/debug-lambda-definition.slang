//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main -g1

[shader("compute")]
[numthreads(1, 1, 1)]
void probe<T>() {}

[host]
void forward<T>(T value) { dispatch(probe<T>, uint3(1, 1, 1))(); }

[host]
void main()
{
    forward(() => 42u);
}

// The runtime closure is eliminated, but its canonical reflection name and definition remain.
// CHECK-DAG: "__lambda_type(\"debug-lambda-definition\", _Sh{{[0-9A-F]+}})"
// CHECK-DAG: OpDebugLambda {{.*}} 13 16
