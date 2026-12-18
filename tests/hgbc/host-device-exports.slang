// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry computeMain
//TEST:SIMPLE(filecheck=INVALID,exit-code=2): -target hlsl -entry hostHelper

// An unavailable host body must not introduce unresolved symbols into the device link.
extern uint externalHostHelper(uint value);

// An explicit export cannot make a host definition available to device programs.
[host]
export uint hostHelper(uint value)
{
    return externalHostHelper(value);
}

[host]
export uint genericHostHelper<T>(uint value)
{
    return hostHelper(value);
}

// Exporting a class also exports its conformance. Neither is part of the shader, even
// when the exported constructor pulls the class into the link through its result type.
public interface IMaterial
{
    uint getValue();
}

export public class Material : IMaterial
{
    uint value;

    [host]
    export public __init(uint initial) { value = initial; }

    public uint getValue() { return value; }
}

// Global uniform layout must survive the early device-program DCE.
uniform uint bias;
RWStructuredBuffer<uint> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    __target_switch
    {
    case hgbc:
        output[tid.x] = hostHelper(tid.x);
    default:
        output[tid.x] = bias + 42;
    }
}

// CHECK-NOT: hostHelper
// CHECK-NOT: genericHostHelper
// CHECK-NOT: externalHostHelper
// CHECK: computeMain
// CHECK-NOT: hostHelper
// CHECK-NOT: genericHostHelper
// CHECK-NOT: externalHostHelper
// INVALID: host function 'hostHelper' is referenced by a device program
