//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// Positive (compile + validate, non-folded): a runtime count produces a real
// emitted shift on the erased tag — the shape class that must survive
// SPIR-V validation (the bool-tag variant of which is pinned as rejected in
// tests/diagnostics/enum-shift-compound-bool-tag-14727.slang). The filecheck
// is deliberately a bare entry-point smoke: the leg's value is the validation
// itself, which runs when the suite has SLANG_RUN_SPIRV_VALIDATION set.
//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry spirvMain -stage compute

// Pin compound shift-assign on an enum lvalue (shader-slang/slang#14727):
// `e <<= count` and `e >>= count` type-check through the `operator<<=`/
// `operator>>=` overloads declared over `E : __EnumType`, which shift the
// enum's tag representation and write the result back through the lvalue.
// Covered: builtin-integer and enum counts, a scoped `enum class`, a 64-bit
// tag (no truncation through the count or the result), and the compound
// expression's own value (its type stays the enum). The enum-as-shift-count
// form with a builtin-integer lvalue is covered by
// enum-shift-count-14722.slang; the inference mechanism and its gates by
// enum-generic-builtin-arg-14722.slang and
// tests/diagnostics/enum-generic-builtin-arg-invalid-14722.slang.

enum E : uint { A = 3, B = 4 }
enum class Scoped : int { S1 = 2 }
enum Big : uint64_t { V = 0x100000000 }
enum Count : uint { N1 = 1 }

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0], stride=4):out,name=outb
RWStructuredBuffer<uint> outb;
//TEST_INPUT:ubuffer(data=[0], stride=8):out,name=outb64
RWStructuredBuffer<uint64_t> outb64;

[numthreads(1, 1, 1)]
void computeMain()
{
    E e = E.A;
    e <<= 1;
    // CHECK: 6
    outb[0] = uint(e);
    e >>= 1;
    // CHECK: 3
    outb[1] = uint(e);
    E e2 = E.A;
    e2 <<= E.B;
    // CHECK: 48
    outb[2] = uint(e2);
    E e4 = E.B;
    e4 >>= Count.N1; // the right-shift form takes an enum count too
    // CHECK: 2
    outb[3] = uint(e4);
    Scoped s = Scoped.S1;
    s <<= 2;
    // CHECK: 8
    outb[4] = uint(s);
    E e3 = E.B;
    E r = (e3 <<= 1);
    // CHECK: 8
    outb[5] = uint(r);
    Big b = Big.V;
    b >>= 1;
    outb64[0] = uint64_t(b);
    // CHECK: 2147483648
}

[numthreads(1, 1, 1)]
void spirvMain()
{
    E e = E.B;
    e <<= outb[0]; // a runtime count: the emitted shift must validate
}

// SPIRV: OpEntryPoint
