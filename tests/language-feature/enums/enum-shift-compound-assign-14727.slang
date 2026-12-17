//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

enum E : uint { A = 3, B = 4 }
enum class Scoped : int { S1 = 2 }
enum Big : uint64_t { V = 0x100000000 }

//TEST_INPUT:ubuffer(data=[0 0 0 0 0], stride=4):out,name=outb
RWStructuredBuffer<uint> outb;
//TEST_INPUT:ubuffer(data=[0], stride=8):out,name=outb64
RWStructuredBuffer<uint64_t> outb64;

[numthreads(1,1,1)]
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
    Scoped s = Scoped.S1;
    s <<= 2;
    // CHECK: 8
    outb[3] = uint(s);
    Big b = Big.V;
    b >>= 1;
    outb64[0] = uint64_t(b);
    E e3 = E.B;
    E r = (e3 <<= 1);
    // CHECK: 8
    outb[4] = uint(r);
    // CHECK: 2147483648
}
