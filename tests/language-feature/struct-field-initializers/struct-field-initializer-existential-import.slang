// A field initializer that opens an existential keeps its temporary in a scope of its own, which
// is reachable only from the initializer expression. This test checks that such an initializer
// survives serialization: the `struct` comes from a precompiled module, and constructing it here
// evaluates the deserialized initializer.

//TEST:COMPILE(id=compile): tests/language-feature/struct-field-initializers/struct-field-initializer-existential-module.slang -o tests/language-feature/struct-field-initializers/struct-field-initializer-existential-module.slang-module
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF, wait=compile): -output-using-type

import "struct-field-initializer-existential-module";

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Imported s = Imported();
    // BUF: 5
    outputBuffer[0] = s.a + s.x;
    // BUF-NEXT: 8
    outputBuffer[1] = sizeof(Imported);
}
