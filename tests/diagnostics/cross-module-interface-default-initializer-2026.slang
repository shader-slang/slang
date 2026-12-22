// A module that uses an earlier language version imports a Slang 2026 module that default-initializes
// an interface-typed field. The imported module's language version decides the severity, so the
// field is an error (E30524) rather than the deprecation warning (E30521) that applies to this
// module's own code.

//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target spirv -entry computeMain -stage compute

import "cross-module-interface-default-initializer-2026-helper.slang";

RWStructuredBuffer<int> output;

[numthreads(1, 1, 1)]
void computeMain()
{
    Holder h = {};
    output[0] = h.value;
}

// CHECK-NOT: E30521
// CHECK: error[E30524]: cannot initialize an interface variable with defaults
// CHECK-NEXT: cross-module-interface-default-initializer-2026-helper.slang:15:
// CHECK-NOT: E30521
