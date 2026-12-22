// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// There are no free host entries in this library. The imports include both
// unspecialized generic helpers and the concrete identity function.
import slang.runtime;
import reflection_types;

export public class Options
{
    public uint samples;
    public bool visible;

    [host]
    export public __init(uint n)
    {
        samples = n;
        visible = true;
    }
}
