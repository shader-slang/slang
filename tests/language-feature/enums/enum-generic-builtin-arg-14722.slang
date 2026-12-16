//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// Cover the generic argument inference that accepts an enum where a
// builtin-interface-constrained type parameter is expected — the mechanism
// behind shader-slang/slang#14722. If an enum argument does not itself
// conform to the constraint but its tag type does, as with
// `T : __BuiltinIntegerType` and `enum E : uint`, inference nominates the
// tag type for the type parameter, and argument coercion then applies the
// implicit enum-to-tag conversion — the same conversion that makes
// `let x : uint = E.A;` compile. A scoped `enum class` decays the same way,
// because the enum-to-tag conversion is not limited to unscoped enums. The
// compound shift form accepts an enum shift amount through the same inference.

T myFunc< T : __BuiltinIntegerType >( T value) { return value; }

enum E : uint { A = 3, B = 7, C }
enum class Scoped : int { S1 = 2, S2 }

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let y = myFunc(E.A); // infers T = uint, the tag type of E
    // CHECK: 3
    outputBuffer[0] = y;
    let s = myFunc(Scoped.S1); // scoped enum: the same tag-type inference
    // CHECK: 2
    outputBuffer[1] = uint(s);
    uint acc = 0xF0;
    acc <<= E.B; // the compound form takes an enum shift amount as well
    // CHECK: 30720
    outputBuffer[2] = acc;
}
