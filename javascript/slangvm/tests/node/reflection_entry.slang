// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

[__AttributeUsage(_AttributeTargets.Param)]
struct ChannelAttribute { string label; }

export public class Samples
{
    public float3 values[4];
    public uint indices[8];

    [host]
    export public __init() {}
}

[host]
void main(float gain, [Channel("left")] Samples left, Samples right)
{
    left.values[0] = right.values[0] * gain;
}

[host]
void reset() {}
