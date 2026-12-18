//TEST:COMPILE(id=compile): tests/serialization/constexpr-value-pack-module.slang -o tests/serialization/constexpr-value-pack-module.slang-module
//TEST:SIMPLE(filecheck=IR, wait=compile): -dump-module tests/serialization/constexpr-value-pack-module.slang-module
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF, wait=compile):-output-using-type -xslang -r -xslang tests/serialization/constexpr-value-pack-module.slang-module

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer

// A compile-time value pack survives the round trip through a binary module. `total` in the
// module takes a `Dims<4, 8>`, and this file names `Dims<4, 8>` on its own, so the call compiles
// only if the pack that is read back from the module is the same instruction as the pack that
// is lowered here.

import "constexpr-value-pack-module";

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Dims<4, 8> d;
    d.data[0] = 1;
    d.data[1] = 30;

    // (4 + 8) + 30
    // BUF: 42
    outputBuffer[0] = total(d);
}

// The binary module holds the pack as the new instruction.
// IR: constexprMakeValuePack(4 : Int, 8 : Int)
