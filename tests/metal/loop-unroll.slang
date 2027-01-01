//TEST:SIMPLE(filecheck=CHECK): -target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=LIB): -target metallib -entry computeMain -stage compute
RWStructuredBuffer<float> o;
[numthreads(1,1,1)] void computeMain() { float a = 0;
    // CHECK: #pragma clang loop unroll({{enable}})
    // CHECK-NEXT: for(;;)
    [unroll] for (int i = 0; i < 4; ++i) a += o[i];
    // CHECK: #pragma clang loop unroll({{disable}})
    // CHECK-NEXT: for(;;)
    [loop] for (int i = 0; i < 4; ++i) a *= o[i + 4];
    o[0] = a;
}
// LIB: @computeMain
