// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
[__AttributeUsage(_AttributeTargets.Struct)]
public struct OriginAttribute { string source; }

[__AttributeUsage(_AttributeTargets.Var)]
[Origin("Hz")]
public struct FrequencyAttribute
{
    float lower;
    float upper;
    int count;
    string title;
}

[__AttributeUsage(_AttributeTargets.Var)]
public struct UnitAttribute { string name; }
