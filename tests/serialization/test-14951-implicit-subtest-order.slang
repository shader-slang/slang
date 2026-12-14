//TEST:COMPILE: tests/serialization/test-14951-implicit-subtest-order.slang -o tests/serialization/test-14951-implicit-subtest-order.slang-module
//TEST:SIMPLE(filecheck=CHECK): -dump-module tests/serialization/test-14951-implicit-subtest-order.slang-module
//TEST:COMPILE(id=unrelated): tests/serialization/test-14951-implicit-subtest-order.slang -o tests/serialization/test-14951-implicit-subtest-order-unrelated.slang-module
//TEST:SIMPLE(filecheck=CHECK): -dump-module tests/serialization/test-14951-implicit-subtest-order.slang-module
//TEST:SIMPLE(filecheck=CHECK): -dump-module tests/serialization/test-14951-implicit-subtest-order-unrelated.slang-module

// The second line reads the module that the first line writes, so the
// subtests of this file are dependent: when slang-test keeps the default
// order of the subtests of one file and one device key, stage-2 always
// finds the module. The third line has an 'id=' but no 'wait=' on the
// fourth line: the fourth line still has to wait for the first line
// through the default order, so an 'id=' line cannot split the chain.
// The fourth line deliberately reads the module of the FIRST line, not
// the one the third line writes - the fourth line must keep both waits,
// and reading the first line's module is what proves it - and the fifth
// line reads the module of the third line, so both halves of the wait
// are covered. Do not "simplify" the fourth line to read the third
// line's module: the scheduler already runs an 'id=' line before every
// line without one, so that would quietly stop testing the chain.
//
// The missing order this file guards against only shows in a run with
// more than one test server: with one server, slang-test runs one
// subtest at a time, so a broken build still passes this file. The
// stage-2 dump also opens whatever module file is in the tree, and
// slang-test does not delete the artifact between runs, so delete the
// modules before re-checking a failure on a used checkout. A default
// run also retries a failed subtest after the other subtests finished -
// the retry then finds the module the failed attempt's stage-1 wrote -
// so on a broken build this file still shows green, and only the
// 'Retrying failed tests' line of the log carries the signal. Run with
// -disable-retries to see the failure.
//
// The module below is generated padding - the same small struct and
// function group repeated 400 times - kept in one piece so the file can
// be regenerated mechanically. Only the margin matters: stage-1 has to
// outlast the process start and file open of stage-2, so a much smaller
// module gives the same guarantee, and this file keeps the margin wide.
// The FileCheck rules that stage-2 consumes sit at the end of the file.

module test_14951_implicit_subtest_order;


public struct S0
{
    public int x; public int y; public int z; public int w;

    public S0 scale(int s)
    {
        S0 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S0 step0(S0 a, S0 b)
{
    S0 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine0(c, b.scale(3)).scale(2);
}

S0 combine0(S0 a, S0 b)
{
    S0 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S1
{
    public int x; public int y; public int z; public int w;

    public S1 scale(int s)
    {
        S1 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S1 step1(S1 a, S1 b)
{
    S1 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine1(c, b.scale(3)).scale(2);
}

S1 combine1(S1 a, S1 b)
{
    S1 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S2
{
    public int x; public int y; public int z; public int w;

    public S2 scale(int s)
    {
        S2 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S2 step2(S2 a, S2 b)
{
    S2 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine2(c, b.scale(3)).scale(2);
}

S2 combine2(S2 a, S2 b)
{
    S2 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S3
{
    public int x; public int y; public int z; public int w;

    public S3 scale(int s)
    {
        S3 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S3 step3(S3 a, S3 b)
{
    S3 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine3(c, b.scale(3)).scale(2);
}

S3 combine3(S3 a, S3 b)
{
    S3 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S4
{
    public int x; public int y; public int z; public int w;

    public S4 scale(int s)
    {
        S4 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S4 step4(S4 a, S4 b)
{
    S4 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine4(c, b.scale(3)).scale(2);
}

S4 combine4(S4 a, S4 b)
{
    S4 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S5
{
    public int x; public int y; public int z; public int w;

    public S5 scale(int s)
    {
        S5 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S5 step5(S5 a, S5 b)
{
    S5 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine5(c, b.scale(3)).scale(2);
}

S5 combine5(S5 a, S5 b)
{
    S5 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S6
{
    public int x; public int y; public int z; public int w;

    public S6 scale(int s)
    {
        S6 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S6 step6(S6 a, S6 b)
{
    S6 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine6(c, b.scale(3)).scale(2);
}

S6 combine6(S6 a, S6 b)
{
    S6 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S7
{
    public int x; public int y; public int z; public int w;

    public S7 scale(int s)
    {
        S7 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S7 step7(S7 a, S7 b)
{
    S7 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine7(c, b.scale(3)).scale(2);
}

S7 combine7(S7 a, S7 b)
{
    S7 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S8
{
    public int x; public int y; public int z; public int w;

    public S8 scale(int s)
    {
        S8 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S8 step8(S8 a, S8 b)
{
    S8 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine8(c, b.scale(3)).scale(2);
}

S8 combine8(S8 a, S8 b)
{
    S8 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S9
{
    public int x; public int y; public int z; public int w;

    public S9 scale(int s)
    {
        S9 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S9 step9(S9 a, S9 b)
{
    S9 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine9(c, b.scale(3)).scale(2);
}

S9 combine9(S9 a, S9 b)
{
    S9 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S10
{
    public int x; public int y; public int z; public int w;

    public S10 scale(int s)
    {
        S10 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S10 step10(S10 a, S10 b)
{
    S10 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine10(c, b.scale(3)).scale(2);
}

S10 combine10(S10 a, S10 b)
{
    S10 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S11
{
    public int x; public int y; public int z; public int w;

    public S11 scale(int s)
    {
        S11 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S11 step11(S11 a, S11 b)
{
    S11 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine11(c, b.scale(3)).scale(2);
}

S11 combine11(S11 a, S11 b)
{
    S11 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S12
{
    public int x; public int y; public int z; public int w;

    public S12 scale(int s)
    {
        S12 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S12 step12(S12 a, S12 b)
{
    S12 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine12(c, b.scale(3)).scale(2);
}

S12 combine12(S12 a, S12 b)
{
    S12 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S13
{
    public int x; public int y; public int z; public int w;

    public S13 scale(int s)
    {
        S13 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S13 step13(S13 a, S13 b)
{
    S13 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine13(c, b.scale(3)).scale(2);
}

S13 combine13(S13 a, S13 b)
{
    S13 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S14
{
    public int x; public int y; public int z; public int w;

    public S14 scale(int s)
    {
        S14 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S14 step14(S14 a, S14 b)
{
    S14 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine14(c, b.scale(3)).scale(2);
}

S14 combine14(S14 a, S14 b)
{
    S14 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S15
{
    public int x; public int y; public int z; public int w;

    public S15 scale(int s)
    {
        S15 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S15 step15(S15 a, S15 b)
{
    S15 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine15(c, b.scale(3)).scale(2);
}

S15 combine15(S15 a, S15 b)
{
    S15 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S16
{
    public int x; public int y; public int z; public int w;

    public S16 scale(int s)
    {
        S16 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S16 step16(S16 a, S16 b)
{
    S16 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine16(c, b.scale(3)).scale(2);
}

S16 combine16(S16 a, S16 b)
{
    S16 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S17
{
    public int x; public int y; public int z; public int w;

    public S17 scale(int s)
    {
        S17 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S17 step17(S17 a, S17 b)
{
    S17 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine17(c, b.scale(3)).scale(2);
}

S17 combine17(S17 a, S17 b)
{
    S17 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S18
{
    public int x; public int y; public int z; public int w;

    public S18 scale(int s)
    {
        S18 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S18 step18(S18 a, S18 b)
{
    S18 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine18(c, b.scale(3)).scale(2);
}

S18 combine18(S18 a, S18 b)
{
    S18 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S19
{
    public int x; public int y; public int z; public int w;

    public S19 scale(int s)
    {
        S19 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S19 step19(S19 a, S19 b)
{
    S19 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine19(c, b.scale(3)).scale(2);
}

S19 combine19(S19 a, S19 b)
{
    S19 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S20
{
    public int x; public int y; public int z; public int w;

    public S20 scale(int s)
    {
        S20 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S20 step20(S20 a, S20 b)
{
    S20 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine20(c, b.scale(3)).scale(2);
}

S20 combine20(S20 a, S20 b)
{
    S20 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S21
{
    public int x; public int y; public int z; public int w;

    public S21 scale(int s)
    {
        S21 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S21 step21(S21 a, S21 b)
{
    S21 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine21(c, b.scale(3)).scale(2);
}

S21 combine21(S21 a, S21 b)
{
    S21 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S22
{
    public int x; public int y; public int z; public int w;

    public S22 scale(int s)
    {
        S22 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S22 step22(S22 a, S22 b)
{
    S22 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine22(c, b.scale(3)).scale(2);
}

S22 combine22(S22 a, S22 b)
{
    S22 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S23
{
    public int x; public int y; public int z; public int w;

    public S23 scale(int s)
    {
        S23 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S23 step23(S23 a, S23 b)
{
    S23 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine23(c, b.scale(3)).scale(2);
}

S23 combine23(S23 a, S23 b)
{
    S23 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S24
{
    public int x; public int y; public int z; public int w;

    public S24 scale(int s)
    {
        S24 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S24 step24(S24 a, S24 b)
{
    S24 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine24(c, b.scale(3)).scale(2);
}

S24 combine24(S24 a, S24 b)
{
    S24 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S25
{
    public int x; public int y; public int z; public int w;

    public S25 scale(int s)
    {
        S25 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S25 step25(S25 a, S25 b)
{
    S25 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine25(c, b.scale(3)).scale(2);
}

S25 combine25(S25 a, S25 b)
{
    S25 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S26
{
    public int x; public int y; public int z; public int w;

    public S26 scale(int s)
    {
        S26 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S26 step26(S26 a, S26 b)
{
    S26 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine26(c, b.scale(3)).scale(2);
}

S26 combine26(S26 a, S26 b)
{
    S26 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S27
{
    public int x; public int y; public int z; public int w;

    public S27 scale(int s)
    {
        S27 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S27 step27(S27 a, S27 b)
{
    S27 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine27(c, b.scale(3)).scale(2);
}

S27 combine27(S27 a, S27 b)
{
    S27 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S28
{
    public int x; public int y; public int z; public int w;

    public S28 scale(int s)
    {
        S28 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S28 step28(S28 a, S28 b)
{
    S28 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine28(c, b.scale(3)).scale(2);
}

S28 combine28(S28 a, S28 b)
{
    S28 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S29
{
    public int x; public int y; public int z; public int w;

    public S29 scale(int s)
    {
        S29 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S29 step29(S29 a, S29 b)
{
    S29 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine29(c, b.scale(3)).scale(2);
}

S29 combine29(S29 a, S29 b)
{
    S29 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S30
{
    public int x; public int y; public int z; public int w;

    public S30 scale(int s)
    {
        S30 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S30 step30(S30 a, S30 b)
{
    S30 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine30(c, b.scale(3)).scale(2);
}

S30 combine30(S30 a, S30 b)
{
    S30 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S31
{
    public int x; public int y; public int z; public int w;

    public S31 scale(int s)
    {
        S31 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S31 step31(S31 a, S31 b)
{
    S31 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine31(c, b.scale(3)).scale(2);
}

S31 combine31(S31 a, S31 b)
{
    S31 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S32
{
    public int x; public int y; public int z; public int w;

    public S32 scale(int s)
    {
        S32 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S32 step32(S32 a, S32 b)
{
    S32 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine32(c, b.scale(3)).scale(2);
}

S32 combine32(S32 a, S32 b)
{
    S32 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S33
{
    public int x; public int y; public int z; public int w;

    public S33 scale(int s)
    {
        S33 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S33 step33(S33 a, S33 b)
{
    S33 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine33(c, b.scale(3)).scale(2);
}

S33 combine33(S33 a, S33 b)
{
    S33 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S34
{
    public int x; public int y; public int z; public int w;

    public S34 scale(int s)
    {
        S34 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S34 step34(S34 a, S34 b)
{
    S34 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine34(c, b.scale(3)).scale(2);
}

S34 combine34(S34 a, S34 b)
{
    S34 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S35
{
    public int x; public int y; public int z; public int w;

    public S35 scale(int s)
    {
        S35 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S35 step35(S35 a, S35 b)
{
    S35 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine35(c, b.scale(3)).scale(2);
}

S35 combine35(S35 a, S35 b)
{
    S35 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S36
{
    public int x; public int y; public int z; public int w;

    public S36 scale(int s)
    {
        S36 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S36 step36(S36 a, S36 b)
{
    S36 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine36(c, b.scale(3)).scale(2);
}

S36 combine36(S36 a, S36 b)
{
    S36 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S37
{
    public int x; public int y; public int z; public int w;

    public S37 scale(int s)
    {
        S37 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S37 step37(S37 a, S37 b)
{
    S37 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine37(c, b.scale(3)).scale(2);
}

S37 combine37(S37 a, S37 b)
{
    S37 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S38
{
    public int x; public int y; public int z; public int w;

    public S38 scale(int s)
    {
        S38 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S38 step38(S38 a, S38 b)
{
    S38 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine38(c, b.scale(3)).scale(2);
}

S38 combine38(S38 a, S38 b)
{
    S38 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S39
{
    public int x; public int y; public int z; public int w;

    public S39 scale(int s)
    {
        S39 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S39 step39(S39 a, S39 b)
{
    S39 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine39(c, b.scale(3)).scale(2);
}

S39 combine39(S39 a, S39 b)
{
    S39 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S40
{
    public int x; public int y; public int z; public int w;

    public S40 scale(int s)
    {
        S40 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S40 step40(S40 a, S40 b)
{
    S40 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine40(c, b.scale(3)).scale(2);
}

S40 combine40(S40 a, S40 b)
{
    S40 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S41
{
    public int x; public int y; public int z; public int w;

    public S41 scale(int s)
    {
        S41 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S41 step41(S41 a, S41 b)
{
    S41 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine41(c, b.scale(3)).scale(2);
}

S41 combine41(S41 a, S41 b)
{
    S41 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S42
{
    public int x; public int y; public int z; public int w;

    public S42 scale(int s)
    {
        S42 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S42 step42(S42 a, S42 b)
{
    S42 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine42(c, b.scale(3)).scale(2);
}

S42 combine42(S42 a, S42 b)
{
    S42 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S43
{
    public int x; public int y; public int z; public int w;

    public S43 scale(int s)
    {
        S43 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S43 step43(S43 a, S43 b)
{
    S43 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine43(c, b.scale(3)).scale(2);
}

S43 combine43(S43 a, S43 b)
{
    S43 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S44
{
    public int x; public int y; public int z; public int w;

    public S44 scale(int s)
    {
        S44 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S44 step44(S44 a, S44 b)
{
    S44 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine44(c, b.scale(3)).scale(2);
}

S44 combine44(S44 a, S44 b)
{
    S44 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S45
{
    public int x; public int y; public int z; public int w;

    public S45 scale(int s)
    {
        S45 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S45 step45(S45 a, S45 b)
{
    S45 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine45(c, b.scale(3)).scale(2);
}

S45 combine45(S45 a, S45 b)
{
    S45 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S46
{
    public int x; public int y; public int z; public int w;

    public S46 scale(int s)
    {
        S46 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S46 step46(S46 a, S46 b)
{
    S46 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine46(c, b.scale(3)).scale(2);
}

S46 combine46(S46 a, S46 b)
{
    S46 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S47
{
    public int x; public int y; public int z; public int w;

    public S47 scale(int s)
    {
        S47 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S47 step47(S47 a, S47 b)
{
    S47 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine47(c, b.scale(3)).scale(2);
}

S47 combine47(S47 a, S47 b)
{
    S47 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S48
{
    public int x; public int y; public int z; public int w;

    public S48 scale(int s)
    {
        S48 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S48 step48(S48 a, S48 b)
{
    S48 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine48(c, b.scale(3)).scale(2);
}

S48 combine48(S48 a, S48 b)
{
    S48 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S49
{
    public int x; public int y; public int z; public int w;

    public S49 scale(int s)
    {
        S49 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S49 step49(S49 a, S49 b)
{
    S49 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine49(c, b.scale(3)).scale(2);
}

S49 combine49(S49 a, S49 b)
{
    S49 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S50
{
    public int x; public int y; public int z; public int w;

    public S50 scale(int s)
    {
        S50 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S50 step50(S50 a, S50 b)
{
    S50 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine50(c, b.scale(3)).scale(2);
}

S50 combine50(S50 a, S50 b)
{
    S50 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S51
{
    public int x; public int y; public int z; public int w;

    public S51 scale(int s)
    {
        S51 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S51 step51(S51 a, S51 b)
{
    S51 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine51(c, b.scale(3)).scale(2);
}

S51 combine51(S51 a, S51 b)
{
    S51 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S52
{
    public int x; public int y; public int z; public int w;

    public S52 scale(int s)
    {
        S52 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S52 step52(S52 a, S52 b)
{
    S52 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine52(c, b.scale(3)).scale(2);
}

S52 combine52(S52 a, S52 b)
{
    S52 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S53
{
    public int x; public int y; public int z; public int w;

    public S53 scale(int s)
    {
        S53 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S53 step53(S53 a, S53 b)
{
    S53 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine53(c, b.scale(3)).scale(2);
}

S53 combine53(S53 a, S53 b)
{
    S53 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S54
{
    public int x; public int y; public int z; public int w;

    public S54 scale(int s)
    {
        S54 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S54 step54(S54 a, S54 b)
{
    S54 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine54(c, b.scale(3)).scale(2);
}

S54 combine54(S54 a, S54 b)
{
    S54 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S55
{
    public int x; public int y; public int z; public int w;

    public S55 scale(int s)
    {
        S55 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S55 step55(S55 a, S55 b)
{
    S55 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine55(c, b.scale(3)).scale(2);
}

S55 combine55(S55 a, S55 b)
{
    S55 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S56
{
    public int x; public int y; public int z; public int w;

    public S56 scale(int s)
    {
        S56 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S56 step56(S56 a, S56 b)
{
    S56 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine56(c, b.scale(3)).scale(2);
}

S56 combine56(S56 a, S56 b)
{
    S56 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S57
{
    public int x; public int y; public int z; public int w;

    public S57 scale(int s)
    {
        S57 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S57 step57(S57 a, S57 b)
{
    S57 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine57(c, b.scale(3)).scale(2);
}

S57 combine57(S57 a, S57 b)
{
    S57 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S58
{
    public int x; public int y; public int z; public int w;

    public S58 scale(int s)
    {
        S58 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S58 step58(S58 a, S58 b)
{
    S58 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine58(c, b.scale(3)).scale(2);
}

S58 combine58(S58 a, S58 b)
{
    S58 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S59
{
    public int x; public int y; public int z; public int w;

    public S59 scale(int s)
    {
        S59 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S59 step59(S59 a, S59 b)
{
    S59 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine59(c, b.scale(3)).scale(2);
}

S59 combine59(S59 a, S59 b)
{
    S59 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S60
{
    public int x; public int y; public int z; public int w;

    public S60 scale(int s)
    {
        S60 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S60 step60(S60 a, S60 b)
{
    S60 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine60(c, b.scale(3)).scale(2);
}

S60 combine60(S60 a, S60 b)
{
    S60 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S61
{
    public int x; public int y; public int z; public int w;

    public S61 scale(int s)
    {
        S61 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S61 step61(S61 a, S61 b)
{
    S61 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine61(c, b.scale(3)).scale(2);
}

S61 combine61(S61 a, S61 b)
{
    S61 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S62
{
    public int x; public int y; public int z; public int w;

    public S62 scale(int s)
    {
        S62 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S62 step62(S62 a, S62 b)
{
    S62 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine62(c, b.scale(3)).scale(2);
}

S62 combine62(S62 a, S62 b)
{
    S62 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S63
{
    public int x; public int y; public int z; public int w;

    public S63 scale(int s)
    {
        S63 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S63 step63(S63 a, S63 b)
{
    S63 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine63(c, b.scale(3)).scale(2);
}

S63 combine63(S63 a, S63 b)
{
    S63 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S64
{
    public int x; public int y; public int z; public int w;

    public S64 scale(int s)
    {
        S64 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S64 step64(S64 a, S64 b)
{
    S64 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine64(c, b.scale(3)).scale(2);
}

S64 combine64(S64 a, S64 b)
{
    S64 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S65
{
    public int x; public int y; public int z; public int w;

    public S65 scale(int s)
    {
        S65 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S65 step65(S65 a, S65 b)
{
    S65 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine65(c, b.scale(3)).scale(2);
}

S65 combine65(S65 a, S65 b)
{
    S65 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S66
{
    public int x; public int y; public int z; public int w;

    public S66 scale(int s)
    {
        S66 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S66 step66(S66 a, S66 b)
{
    S66 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine66(c, b.scale(3)).scale(2);
}

S66 combine66(S66 a, S66 b)
{
    S66 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S67
{
    public int x; public int y; public int z; public int w;

    public S67 scale(int s)
    {
        S67 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S67 step67(S67 a, S67 b)
{
    S67 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine67(c, b.scale(3)).scale(2);
}

S67 combine67(S67 a, S67 b)
{
    S67 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S68
{
    public int x; public int y; public int z; public int w;

    public S68 scale(int s)
    {
        S68 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S68 step68(S68 a, S68 b)
{
    S68 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine68(c, b.scale(3)).scale(2);
}

S68 combine68(S68 a, S68 b)
{
    S68 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S69
{
    public int x; public int y; public int z; public int w;

    public S69 scale(int s)
    {
        S69 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S69 step69(S69 a, S69 b)
{
    S69 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine69(c, b.scale(3)).scale(2);
}

S69 combine69(S69 a, S69 b)
{
    S69 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S70
{
    public int x; public int y; public int z; public int w;

    public S70 scale(int s)
    {
        S70 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S70 step70(S70 a, S70 b)
{
    S70 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine70(c, b.scale(3)).scale(2);
}

S70 combine70(S70 a, S70 b)
{
    S70 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S71
{
    public int x; public int y; public int z; public int w;

    public S71 scale(int s)
    {
        S71 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S71 step71(S71 a, S71 b)
{
    S71 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine71(c, b.scale(3)).scale(2);
}

S71 combine71(S71 a, S71 b)
{
    S71 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S72
{
    public int x; public int y; public int z; public int w;

    public S72 scale(int s)
    {
        S72 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S72 step72(S72 a, S72 b)
{
    S72 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine72(c, b.scale(3)).scale(2);
}

S72 combine72(S72 a, S72 b)
{
    S72 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S73
{
    public int x; public int y; public int z; public int w;

    public S73 scale(int s)
    {
        S73 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S73 step73(S73 a, S73 b)
{
    S73 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine73(c, b.scale(3)).scale(2);
}

S73 combine73(S73 a, S73 b)
{
    S73 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S74
{
    public int x; public int y; public int z; public int w;

    public S74 scale(int s)
    {
        S74 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S74 step74(S74 a, S74 b)
{
    S74 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine74(c, b.scale(3)).scale(2);
}

S74 combine74(S74 a, S74 b)
{
    S74 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S75
{
    public int x; public int y; public int z; public int w;

    public S75 scale(int s)
    {
        S75 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S75 step75(S75 a, S75 b)
{
    S75 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine75(c, b.scale(3)).scale(2);
}

S75 combine75(S75 a, S75 b)
{
    S75 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S76
{
    public int x; public int y; public int z; public int w;

    public S76 scale(int s)
    {
        S76 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S76 step76(S76 a, S76 b)
{
    S76 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine76(c, b.scale(3)).scale(2);
}

S76 combine76(S76 a, S76 b)
{
    S76 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S77
{
    public int x; public int y; public int z; public int w;

    public S77 scale(int s)
    {
        S77 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S77 step77(S77 a, S77 b)
{
    S77 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine77(c, b.scale(3)).scale(2);
}

S77 combine77(S77 a, S77 b)
{
    S77 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S78
{
    public int x; public int y; public int z; public int w;

    public S78 scale(int s)
    {
        S78 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S78 step78(S78 a, S78 b)
{
    S78 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine78(c, b.scale(3)).scale(2);
}

S78 combine78(S78 a, S78 b)
{
    S78 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S79
{
    public int x; public int y; public int z; public int w;

    public S79 scale(int s)
    {
        S79 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S79 step79(S79 a, S79 b)
{
    S79 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine79(c, b.scale(3)).scale(2);
}

S79 combine79(S79 a, S79 b)
{
    S79 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S80
{
    public int x; public int y; public int z; public int w;

    public S80 scale(int s)
    {
        S80 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S80 step80(S80 a, S80 b)
{
    S80 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine80(c, b.scale(3)).scale(2);
}

S80 combine80(S80 a, S80 b)
{
    S80 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S81
{
    public int x; public int y; public int z; public int w;

    public S81 scale(int s)
    {
        S81 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S81 step81(S81 a, S81 b)
{
    S81 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine81(c, b.scale(3)).scale(2);
}

S81 combine81(S81 a, S81 b)
{
    S81 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S82
{
    public int x; public int y; public int z; public int w;

    public S82 scale(int s)
    {
        S82 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S82 step82(S82 a, S82 b)
{
    S82 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine82(c, b.scale(3)).scale(2);
}

S82 combine82(S82 a, S82 b)
{
    S82 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S83
{
    public int x; public int y; public int z; public int w;

    public S83 scale(int s)
    {
        S83 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S83 step83(S83 a, S83 b)
{
    S83 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine83(c, b.scale(3)).scale(2);
}

S83 combine83(S83 a, S83 b)
{
    S83 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S84
{
    public int x; public int y; public int z; public int w;

    public S84 scale(int s)
    {
        S84 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S84 step84(S84 a, S84 b)
{
    S84 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine84(c, b.scale(3)).scale(2);
}

S84 combine84(S84 a, S84 b)
{
    S84 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S85
{
    public int x; public int y; public int z; public int w;

    public S85 scale(int s)
    {
        S85 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S85 step85(S85 a, S85 b)
{
    S85 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine85(c, b.scale(3)).scale(2);
}

S85 combine85(S85 a, S85 b)
{
    S85 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S86
{
    public int x; public int y; public int z; public int w;

    public S86 scale(int s)
    {
        S86 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S86 step86(S86 a, S86 b)
{
    S86 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine86(c, b.scale(3)).scale(2);
}

S86 combine86(S86 a, S86 b)
{
    S86 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S87
{
    public int x; public int y; public int z; public int w;

    public S87 scale(int s)
    {
        S87 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S87 step87(S87 a, S87 b)
{
    S87 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine87(c, b.scale(3)).scale(2);
}

S87 combine87(S87 a, S87 b)
{
    S87 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S88
{
    public int x; public int y; public int z; public int w;

    public S88 scale(int s)
    {
        S88 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S88 step88(S88 a, S88 b)
{
    S88 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine88(c, b.scale(3)).scale(2);
}

S88 combine88(S88 a, S88 b)
{
    S88 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S89
{
    public int x; public int y; public int z; public int w;

    public S89 scale(int s)
    {
        S89 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S89 step89(S89 a, S89 b)
{
    S89 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine89(c, b.scale(3)).scale(2);
}

S89 combine89(S89 a, S89 b)
{
    S89 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S90
{
    public int x; public int y; public int z; public int w;

    public S90 scale(int s)
    {
        S90 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S90 step90(S90 a, S90 b)
{
    S90 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine90(c, b.scale(3)).scale(2);
}

S90 combine90(S90 a, S90 b)
{
    S90 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S91
{
    public int x; public int y; public int z; public int w;

    public S91 scale(int s)
    {
        S91 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S91 step91(S91 a, S91 b)
{
    S91 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine91(c, b.scale(3)).scale(2);
}

S91 combine91(S91 a, S91 b)
{
    S91 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S92
{
    public int x; public int y; public int z; public int w;

    public S92 scale(int s)
    {
        S92 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S92 step92(S92 a, S92 b)
{
    S92 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine92(c, b.scale(3)).scale(2);
}

S92 combine92(S92 a, S92 b)
{
    S92 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S93
{
    public int x; public int y; public int z; public int w;

    public S93 scale(int s)
    {
        S93 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S93 step93(S93 a, S93 b)
{
    S93 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine93(c, b.scale(3)).scale(2);
}

S93 combine93(S93 a, S93 b)
{
    S93 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S94
{
    public int x; public int y; public int z; public int w;

    public S94 scale(int s)
    {
        S94 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S94 step94(S94 a, S94 b)
{
    S94 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine94(c, b.scale(3)).scale(2);
}

S94 combine94(S94 a, S94 b)
{
    S94 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S95
{
    public int x; public int y; public int z; public int w;

    public S95 scale(int s)
    {
        S95 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S95 step95(S95 a, S95 b)
{
    S95 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine95(c, b.scale(3)).scale(2);
}

S95 combine95(S95 a, S95 b)
{
    S95 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S96
{
    public int x; public int y; public int z; public int w;

    public S96 scale(int s)
    {
        S96 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S96 step96(S96 a, S96 b)
{
    S96 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine96(c, b.scale(3)).scale(2);
}

S96 combine96(S96 a, S96 b)
{
    S96 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S97
{
    public int x; public int y; public int z; public int w;

    public S97 scale(int s)
    {
        S97 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S97 step97(S97 a, S97 b)
{
    S97 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine97(c, b.scale(3)).scale(2);
}

S97 combine97(S97 a, S97 b)
{
    S97 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S98
{
    public int x; public int y; public int z; public int w;

    public S98 scale(int s)
    {
        S98 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S98 step98(S98 a, S98 b)
{
    S98 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine98(c, b.scale(3)).scale(2);
}

S98 combine98(S98 a, S98 b)
{
    S98 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S99
{
    public int x; public int y; public int z; public int w;

    public S99 scale(int s)
    {
        S99 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S99 step99(S99 a, S99 b)
{
    S99 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine99(c, b.scale(3)).scale(2);
}

S99 combine99(S99 a, S99 b)
{
    S99 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S100
{
    public int x; public int y; public int z; public int w;

    public S100 scale(int s)
    {
        S100 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S100 step100(S100 a, S100 b)
{
    S100 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine100(c, b.scale(3)).scale(2);
}

S100 combine100(S100 a, S100 b)
{
    S100 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S101
{
    public int x; public int y; public int z; public int w;

    public S101 scale(int s)
    {
        S101 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S101 step101(S101 a, S101 b)
{
    S101 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine101(c, b.scale(3)).scale(2);
}

S101 combine101(S101 a, S101 b)
{
    S101 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S102
{
    public int x; public int y; public int z; public int w;

    public S102 scale(int s)
    {
        S102 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S102 step102(S102 a, S102 b)
{
    S102 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine102(c, b.scale(3)).scale(2);
}

S102 combine102(S102 a, S102 b)
{
    S102 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S103
{
    public int x; public int y; public int z; public int w;

    public S103 scale(int s)
    {
        S103 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S103 step103(S103 a, S103 b)
{
    S103 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine103(c, b.scale(3)).scale(2);
}

S103 combine103(S103 a, S103 b)
{
    S103 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S104
{
    public int x; public int y; public int z; public int w;

    public S104 scale(int s)
    {
        S104 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S104 step104(S104 a, S104 b)
{
    S104 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine104(c, b.scale(3)).scale(2);
}

S104 combine104(S104 a, S104 b)
{
    S104 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S105
{
    public int x; public int y; public int z; public int w;

    public S105 scale(int s)
    {
        S105 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S105 step105(S105 a, S105 b)
{
    S105 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine105(c, b.scale(3)).scale(2);
}

S105 combine105(S105 a, S105 b)
{
    S105 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S106
{
    public int x; public int y; public int z; public int w;

    public S106 scale(int s)
    {
        S106 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S106 step106(S106 a, S106 b)
{
    S106 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine106(c, b.scale(3)).scale(2);
}

S106 combine106(S106 a, S106 b)
{
    S106 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S107
{
    public int x; public int y; public int z; public int w;

    public S107 scale(int s)
    {
        S107 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S107 step107(S107 a, S107 b)
{
    S107 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine107(c, b.scale(3)).scale(2);
}

S107 combine107(S107 a, S107 b)
{
    S107 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S108
{
    public int x; public int y; public int z; public int w;

    public S108 scale(int s)
    {
        S108 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S108 step108(S108 a, S108 b)
{
    S108 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine108(c, b.scale(3)).scale(2);
}

S108 combine108(S108 a, S108 b)
{
    S108 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S109
{
    public int x; public int y; public int z; public int w;

    public S109 scale(int s)
    {
        S109 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S109 step109(S109 a, S109 b)
{
    S109 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine109(c, b.scale(3)).scale(2);
}

S109 combine109(S109 a, S109 b)
{
    S109 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S110
{
    public int x; public int y; public int z; public int w;

    public S110 scale(int s)
    {
        S110 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S110 step110(S110 a, S110 b)
{
    S110 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine110(c, b.scale(3)).scale(2);
}

S110 combine110(S110 a, S110 b)
{
    S110 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S111
{
    public int x; public int y; public int z; public int w;

    public S111 scale(int s)
    {
        S111 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S111 step111(S111 a, S111 b)
{
    S111 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine111(c, b.scale(3)).scale(2);
}

S111 combine111(S111 a, S111 b)
{
    S111 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S112
{
    public int x; public int y; public int z; public int w;

    public S112 scale(int s)
    {
        S112 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S112 step112(S112 a, S112 b)
{
    S112 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine112(c, b.scale(3)).scale(2);
}

S112 combine112(S112 a, S112 b)
{
    S112 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S113
{
    public int x; public int y; public int z; public int w;

    public S113 scale(int s)
    {
        S113 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S113 step113(S113 a, S113 b)
{
    S113 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine113(c, b.scale(3)).scale(2);
}

S113 combine113(S113 a, S113 b)
{
    S113 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S114
{
    public int x; public int y; public int z; public int w;

    public S114 scale(int s)
    {
        S114 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S114 step114(S114 a, S114 b)
{
    S114 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine114(c, b.scale(3)).scale(2);
}

S114 combine114(S114 a, S114 b)
{
    S114 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S115
{
    public int x; public int y; public int z; public int w;

    public S115 scale(int s)
    {
        S115 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S115 step115(S115 a, S115 b)
{
    S115 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine115(c, b.scale(3)).scale(2);
}

S115 combine115(S115 a, S115 b)
{
    S115 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S116
{
    public int x; public int y; public int z; public int w;

    public S116 scale(int s)
    {
        S116 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S116 step116(S116 a, S116 b)
{
    S116 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine116(c, b.scale(3)).scale(2);
}

S116 combine116(S116 a, S116 b)
{
    S116 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S117
{
    public int x; public int y; public int z; public int w;

    public S117 scale(int s)
    {
        S117 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S117 step117(S117 a, S117 b)
{
    S117 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine117(c, b.scale(3)).scale(2);
}

S117 combine117(S117 a, S117 b)
{
    S117 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S118
{
    public int x; public int y; public int z; public int w;

    public S118 scale(int s)
    {
        S118 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S118 step118(S118 a, S118 b)
{
    S118 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine118(c, b.scale(3)).scale(2);
}

S118 combine118(S118 a, S118 b)
{
    S118 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S119
{
    public int x; public int y; public int z; public int w;

    public S119 scale(int s)
    {
        S119 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S119 step119(S119 a, S119 b)
{
    S119 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine119(c, b.scale(3)).scale(2);
}

S119 combine119(S119 a, S119 b)
{
    S119 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S120
{
    public int x; public int y; public int z; public int w;

    public S120 scale(int s)
    {
        S120 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S120 step120(S120 a, S120 b)
{
    S120 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine120(c, b.scale(3)).scale(2);
}

S120 combine120(S120 a, S120 b)
{
    S120 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S121
{
    public int x; public int y; public int z; public int w;

    public S121 scale(int s)
    {
        S121 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S121 step121(S121 a, S121 b)
{
    S121 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine121(c, b.scale(3)).scale(2);
}

S121 combine121(S121 a, S121 b)
{
    S121 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S122
{
    public int x; public int y; public int z; public int w;

    public S122 scale(int s)
    {
        S122 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S122 step122(S122 a, S122 b)
{
    S122 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine122(c, b.scale(3)).scale(2);
}

S122 combine122(S122 a, S122 b)
{
    S122 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S123
{
    public int x; public int y; public int z; public int w;

    public S123 scale(int s)
    {
        S123 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S123 step123(S123 a, S123 b)
{
    S123 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine123(c, b.scale(3)).scale(2);
}

S123 combine123(S123 a, S123 b)
{
    S123 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S124
{
    public int x; public int y; public int z; public int w;

    public S124 scale(int s)
    {
        S124 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S124 step124(S124 a, S124 b)
{
    S124 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine124(c, b.scale(3)).scale(2);
}

S124 combine124(S124 a, S124 b)
{
    S124 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S125
{
    public int x; public int y; public int z; public int w;

    public S125 scale(int s)
    {
        S125 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S125 step125(S125 a, S125 b)
{
    S125 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine125(c, b.scale(3)).scale(2);
}

S125 combine125(S125 a, S125 b)
{
    S125 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S126
{
    public int x; public int y; public int z; public int w;

    public S126 scale(int s)
    {
        S126 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S126 step126(S126 a, S126 b)
{
    S126 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine126(c, b.scale(3)).scale(2);
}

S126 combine126(S126 a, S126 b)
{
    S126 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S127
{
    public int x; public int y; public int z; public int w;

    public S127 scale(int s)
    {
        S127 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S127 step127(S127 a, S127 b)
{
    S127 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine127(c, b.scale(3)).scale(2);
}

S127 combine127(S127 a, S127 b)
{
    S127 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S128
{
    public int x; public int y; public int z; public int w;

    public S128 scale(int s)
    {
        S128 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S128 step128(S128 a, S128 b)
{
    S128 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine128(c, b.scale(3)).scale(2);
}

S128 combine128(S128 a, S128 b)
{
    S128 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S129
{
    public int x; public int y; public int z; public int w;

    public S129 scale(int s)
    {
        S129 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S129 step129(S129 a, S129 b)
{
    S129 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine129(c, b.scale(3)).scale(2);
}

S129 combine129(S129 a, S129 b)
{
    S129 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S130
{
    public int x; public int y; public int z; public int w;

    public S130 scale(int s)
    {
        S130 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S130 step130(S130 a, S130 b)
{
    S130 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine130(c, b.scale(3)).scale(2);
}

S130 combine130(S130 a, S130 b)
{
    S130 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S131
{
    public int x; public int y; public int z; public int w;

    public S131 scale(int s)
    {
        S131 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S131 step131(S131 a, S131 b)
{
    S131 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine131(c, b.scale(3)).scale(2);
}

S131 combine131(S131 a, S131 b)
{
    S131 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S132
{
    public int x; public int y; public int z; public int w;

    public S132 scale(int s)
    {
        S132 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S132 step132(S132 a, S132 b)
{
    S132 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine132(c, b.scale(3)).scale(2);
}

S132 combine132(S132 a, S132 b)
{
    S132 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S133
{
    public int x; public int y; public int z; public int w;

    public S133 scale(int s)
    {
        S133 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S133 step133(S133 a, S133 b)
{
    S133 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine133(c, b.scale(3)).scale(2);
}

S133 combine133(S133 a, S133 b)
{
    S133 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S134
{
    public int x; public int y; public int z; public int w;

    public S134 scale(int s)
    {
        S134 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S134 step134(S134 a, S134 b)
{
    S134 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine134(c, b.scale(3)).scale(2);
}

S134 combine134(S134 a, S134 b)
{
    S134 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S135
{
    public int x; public int y; public int z; public int w;

    public S135 scale(int s)
    {
        S135 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S135 step135(S135 a, S135 b)
{
    S135 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine135(c, b.scale(3)).scale(2);
}

S135 combine135(S135 a, S135 b)
{
    S135 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S136
{
    public int x; public int y; public int z; public int w;

    public S136 scale(int s)
    {
        S136 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S136 step136(S136 a, S136 b)
{
    S136 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine136(c, b.scale(3)).scale(2);
}

S136 combine136(S136 a, S136 b)
{
    S136 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S137
{
    public int x; public int y; public int z; public int w;

    public S137 scale(int s)
    {
        S137 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S137 step137(S137 a, S137 b)
{
    S137 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine137(c, b.scale(3)).scale(2);
}

S137 combine137(S137 a, S137 b)
{
    S137 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S138
{
    public int x; public int y; public int z; public int w;

    public S138 scale(int s)
    {
        S138 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S138 step138(S138 a, S138 b)
{
    S138 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine138(c, b.scale(3)).scale(2);
}

S138 combine138(S138 a, S138 b)
{
    S138 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S139
{
    public int x; public int y; public int z; public int w;

    public S139 scale(int s)
    {
        S139 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S139 step139(S139 a, S139 b)
{
    S139 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine139(c, b.scale(3)).scale(2);
}

S139 combine139(S139 a, S139 b)
{
    S139 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S140
{
    public int x; public int y; public int z; public int w;

    public S140 scale(int s)
    {
        S140 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S140 step140(S140 a, S140 b)
{
    S140 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine140(c, b.scale(3)).scale(2);
}

S140 combine140(S140 a, S140 b)
{
    S140 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S141
{
    public int x; public int y; public int z; public int w;

    public S141 scale(int s)
    {
        S141 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S141 step141(S141 a, S141 b)
{
    S141 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine141(c, b.scale(3)).scale(2);
}

S141 combine141(S141 a, S141 b)
{
    S141 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S142
{
    public int x; public int y; public int z; public int w;

    public S142 scale(int s)
    {
        S142 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S142 step142(S142 a, S142 b)
{
    S142 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine142(c, b.scale(3)).scale(2);
}

S142 combine142(S142 a, S142 b)
{
    S142 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S143
{
    public int x; public int y; public int z; public int w;

    public S143 scale(int s)
    {
        S143 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S143 step143(S143 a, S143 b)
{
    S143 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine143(c, b.scale(3)).scale(2);
}

S143 combine143(S143 a, S143 b)
{
    S143 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S144
{
    public int x; public int y; public int z; public int w;

    public S144 scale(int s)
    {
        S144 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S144 step144(S144 a, S144 b)
{
    S144 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine144(c, b.scale(3)).scale(2);
}

S144 combine144(S144 a, S144 b)
{
    S144 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S145
{
    public int x; public int y; public int z; public int w;

    public S145 scale(int s)
    {
        S145 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S145 step145(S145 a, S145 b)
{
    S145 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine145(c, b.scale(3)).scale(2);
}

S145 combine145(S145 a, S145 b)
{
    S145 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S146
{
    public int x; public int y; public int z; public int w;

    public S146 scale(int s)
    {
        S146 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S146 step146(S146 a, S146 b)
{
    S146 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine146(c, b.scale(3)).scale(2);
}

S146 combine146(S146 a, S146 b)
{
    S146 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S147
{
    public int x; public int y; public int z; public int w;

    public S147 scale(int s)
    {
        S147 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S147 step147(S147 a, S147 b)
{
    S147 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine147(c, b.scale(3)).scale(2);
}

S147 combine147(S147 a, S147 b)
{
    S147 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S148
{
    public int x; public int y; public int z; public int w;

    public S148 scale(int s)
    {
        S148 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S148 step148(S148 a, S148 b)
{
    S148 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine148(c, b.scale(3)).scale(2);
}

S148 combine148(S148 a, S148 b)
{
    S148 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S149
{
    public int x; public int y; public int z; public int w;

    public S149 scale(int s)
    {
        S149 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S149 step149(S149 a, S149 b)
{
    S149 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine149(c, b.scale(3)).scale(2);
}

S149 combine149(S149 a, S149 b)
{
    S149 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S150
{
    public int x; public int y; public int z; public int w;

    public S150 scale(int s)
    {
        S150 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S150 step150(S150 a, S150 b)
{
    S150 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine150(c, b.scale(3)).scale(2);
}

S150 combine150(S150 a, S150 b)
{
    S150 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S151
{
    public int x; public int y; public int z; public int w;

    public S151 scale(int s)
    {
        S151 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S151 step151(S151 a, S151 b)
{
    S151 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine151(c, b.scale(3)).scale(2);
}

S151 combine151(S151 a, S151 b)
{
    S151 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S152
{
    public int x; public int y; public int z; public int w;

    public S152 scale(int s)
    {
        S152 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S152 step152(S152 a, S152 b)
{
    S152 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine152(c, b.scale(3)).scale(2);
}

S152 combine152(S152 a, S152 b)
{
    S152 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S153
{
    public int x; public int y; public int z; public int w;

    public S153 scale(int s)
    {
        S153 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S153 step153(S153 a, S153 b)
{
    S153 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine153(c, b.scale(3)).scale(2);
}

S153 combine153(S153 a, S153 b)
{
    S153 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S154
{
    public int x; public int y; public int z; public int w;

    public S154 scale(int s)
    {
        S154 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S154 step154(S154 a, S154 b)
{
    S154 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine154(c, b.scale(3)).scale(2);
}

S154 combine154(S154 a, S154 b)
{
    S154 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S155
{
    public int x; public int y; public int z; public int w;

    public S155 scale(int s)
    {
        S155 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S155 step155(S155 a, S155 b)
{
    S155 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine155(c, b.scale(3)).scale(2);
}

S155 combine155(S155 a, S155 b)
{
    S155 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S156
{
    public int x; public int y; public int z; public int w;

    public S156 scale(int s)
    {
        S156 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S156 step156(S156 a, S156 b)
{
    S156 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine156(c, b.scale(3)).scale(2);
}

S156 combine156(S156 a, S156 b)
{
    S156 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S157
{
    public int x; public int y; public int z; public int w;

    public S157 scale(int s)
    {
        S157 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S157 step157(S157 a, S157 b)
{
    S157 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine157(c, b.scale(3)).scale(2);
}

S157 combine157(S157 a, S157 b)
{
    S157 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S158
{
    public int x; public int y; public int z; public int w;

    public S158 scale(int s)
    {
        S158 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S158 step158(S158 a, S158 b)
{
    S158 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine158(c, b.scale(3)).scale(2);
}

S158 combine158(S158 a, S158 b)
{
    S158 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S159
{
    public int x; public int y; public int z; public int w;

    public S159 scale(int s)
    {
        S159 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S159 step159(S159 a, S159 b)
{
    S159 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine159(c, b.scale(3)).scale(2);
}

S159 combine159(S159 a, S159 b)
{
    S159 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S160
{
    public int x; public int y; public int z; public int w;

    public S160 scale(int s)
    {
        S160 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S160 step160(S160 a, S160 b)
{
    S160 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine160(c, b.scale(3)).scale(2);
}

S160 combine160(S160 a, S160 b)
{
    S160 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S161
{
    public int x; public int y; public int z; public int w;

    public S161 scale(int s)
    {
        S161 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S161 step161(S161 a, S161 b)
{
    S161 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine161(c, b.scale(3)).scale(2);
}

S161 combine161(S161 a, S161 b)
{
    S161 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S162
{
    public int x; public int y; public int z; public int w;

    public S162 scale(int s)
    {
        S162 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S162 step162(S162 a, S162 b)
{
    S162 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine162(c, b.scale(3)).scale(2);
}

S162 combine162(S162 a, S162 b)
{
    S162 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S163
{
    public int x; public int y; public int z; public int w;

    public S163 scale(int s)
    {
        S163 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S163 step163(S163 a, S163 b)
{
    S163 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine163(c, b.scale(3)).scale(2);
}

S163 combine163(S163 a, S163 b)
{
    S163 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S164
{
    public int x; public int y; public int z; public int w;

    public S164 scale(int s)
    {
        S164 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S164 step164(S164 a, S164 b)
{
    S164 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine164(c, b.scale(3)).scale(2);
}

S164 combine164(S164 a, S164 b)
{
    S164 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S165
{
    public int x; public int y; public int z; public int w;

    public S165 scale(int s)
    {
        S165 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S165 step165(S165 a, S165 b)
{
    S165 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine165(c, b.scale(3)).scale(2);
}

S165 combine165(S165 a, S165 b)
{
    S165 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S166
{
    public int x; public int y; public int z; public int w;

    public S166 scale(int s)
    {
        S166 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S166 step166(S166 a, S166 b)
{
    S166 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine166(c, b.scale(3)).scale(2);
}

S166 combine166(S166 a, S166 b)
{
    S166 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S167
{
    public int x; public int y; public int z; public int w;

    public S167 scale(int s)
    {
        S167 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S167 step167(S167 a, S167 b)
{
    S167 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine167(c, b.scale(3)).scale(2);
}

S167 combine167(S167 a, S167 b)
{
    S167 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S168
{
    public int x; public int y; public int z; public int w;

    public S168 scale(int s)
    {
        S168 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S168 step168(S168 a, S168 b)
{
    S168 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine168(c, b.scale(3)).scale(2);
}

S168 combine168(S168 a, S168 b)
{
    S168 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S169
{
    public int x; public int y; public int z; public int w;

    public S169 scale(int s)
    {
        S169 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S169 step169(S169 a, S169 b)
{
    S169 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine169(c, b.scale(3)).scale(2);
}

S169 combine169(S169 a, S169 b)
{
    S169 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S170
{
    public int x; public int y; public int z; public int w;

    public S170 scale(int s)
    {
        S170 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S170 step170(S170 a, S170 b)
{
    S170 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine170(c, b.scale(3)).scale(2);
}

S170 combine170(S170 a, S170 b)
{
    S170 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S171
{
    public int x; public int y; public int z; public int w;

    public S171 scale(int s)
    {
        S171 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S171 step171(S171 a, S171 b)
{
    S171 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine171(c, b.scale(3)).scale(2);
}

S171 combine171(S171 a, S171 b)
{
    S171 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S172
{
    public int x; public int y; public int z; public int w;

    public S172 scale(int s)
    {
        S172 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S172 step172(S172 a, S172 b)
{
    S172 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine172(c, b.scale(3)).scale(2);
}

S172 combine172(S172 a, S172 b)
{
    S172 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S173
{
    public int x; public int y; public int z; public int w;

    public S173 scale(int s)
    {
        S173 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S173 step173(S173 a, S173 b)
{
    S173 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine173(c, b.scale(3)).scale(2);
}

S173 combine173(S173 a, S173 b)
{
    S173 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S174
{
    public int x; public int y; public int z; public int w;

    public S174 scale(int s)
    {
        S174 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S174 step174(S174 a, S174 b)
{
    S174 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine174(c, b.scale(3)).scale(2);
}

S174 combine174(S174 a, S174 b)
{
    S174 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S175
{
    public int x; public int y; public int z; public int w;

    public S175 scale(int s)
    {
        S175 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S175 step175(S175 a, S175 b)
{
    S175 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine175(c, b.scale(3)).scale(2);
}

S175 combine175(S175 a, S175 b)
{
    S175 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S176
{
    public int x; public int y; public int z; public int w;

    public S176 scale(int s)
    {
        S176 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S176 step176(S176 a, S176 b)
{
    S176 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine176(c, b.scale(3)).scale(2);
}

S176 combine176(S176 a, S176 b)
{
    S176 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S177
{
    public int x; public int y; public int z; public int w;

    public S177 scale(int s)
    {
        S177 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S177 step177(S177 a, S177 b)
{
    S177 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine177(c, b.scale(3)).scale(2);
}

S177 combine177(S177 a, S177 b)
{
    S177 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S178
{
    public int x; public int y; public int z; public int w;

    public S178 scale(int s)
    {
        S178 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S178 step178(S178 a, S178 b)
{
    S178 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine178(c, b.scale(3)).scale(2);
}

S178 combine178(S178 a, S178 b)
{
    S178 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S179
{
    public int x; public int y; public int z; public int w;

    public S179 scale(int s)
    {
        S179 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S179 step179(S179 a, S179 b)
{
    S179 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine179(c, b.scale(3)).scale(2);
}

S179 combine179(S179 a, S179 b)
{
    S179 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S180
{
    public int x; public int y; public int z; public int w;

    public S180 scale(int s)
    {
        S180 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S180 step180(S180 a, S180 b)
{
    S180 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine180(c, b.scale(3)).scale(2);
}

S180 combine180(S180 a, S180 b)
{
    S180 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S181
{
    public int x; public int y; public int z; public int w;

    public S181 scale(int s)
    {
        S181 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S181 step181(S181 a, S181 b)
{
    S181 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine181(c, b.scale(3)).scale(2);
}

S181 combine181(S181 a, S181 b)
{
    S181 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S182
{
    public int x; public int y; public int z; public int w;

    public S182 scale(int s)
    {
        S182 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S182 step182(S182 a, S182 b)
{
    S182 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine182(c, b.scale(3)).scale(2);
}

S182 combine182(S182 a, S182 b)
{
    S182 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S183
{
    public int x; public int y; public int z; public int w;

    public S183 scale(int s)
    {
        S183 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S183 step183(S183 a, S183 b)
{
    S183 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine183(c, b.scale(3)).scale(2);
}

S183 combine183(S183 a, S183 b)
{
    S183 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S184
{
    public int x; public int y; public int z; public int w;

    public S184 scale(int s)
    {
        S184 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S184 step184(S184 a, S184 b)
{
    S184 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine184(c, b.scale(3)).scale(2);
}

S184 combine184(S184 a, S184 b)
{
    S184 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S185
{
    public int x; public int y; public int z; public int w;

    public S185 scale(int s)
    {
        S185 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S185 step185(S185 a, S185 b)
{
    S185 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine185(c, b.scale(3)).scale(2);
}

S185 combine185(S185 a, S185 b)
{
    S185 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S186
{
    public int x; public int y; public int z; public int w;

    public S186 scale(int s)
    {
        S186 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S186 step186(S186 a, S186 b)
{
    S186 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine186(c, b.scale(3)).scale(2);
}

S186 combine186(S186 a, S186 b)
{
    S186 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S187
{
    public int x; public int y; public int z; public int w;

    public S187 scale(int s)
    {
        S187 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S187 step187(S187 a, S187 b)
{
    S187 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine187(c, b.scale(3)).scale(2);
}

S187 combine187(S187 a, S187 b)
{
    S187 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S188
{
    public int x; public int y; public int z; public int w;

    public S188 scale(int s)
    {
        S188 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S188 step188(S188 a, S188 b)
{
    S188 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine188(c, b.scale(3)).scale(2);
}

S188 combine188(S188 a, S188 b)
{
    S188 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S189
{
    public int x; public int y; public int z; public int w;

    public S189 scale(int s)
    {
        S189 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S189 step189(S189 a, S189 b)
{
    S189 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine189(c, b.scale(3)).scale(2);
}

S189 combine189(S189 a, S189 b)
{
    S189 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S190
{
    public int x; public int y; public int z; public int w;

    public S190 scale(int s)
    {
        S190 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S190 step190(S190 a, S190 b)
{
    S190 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine190(c, b.scale(3)).scale(2);
}

S190 combine190(S190 a, S190 b)
{
    S190 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S191
{
    public int x; public int y; public int z; public int w;

    public S191 scale(int s)
    {
        S191 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S191 step191(S191 a, S191 b)
{
    S191 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine191(c, b.scale(3)).scale(2);
}

S191 combine191(S191 a, S191 b)
{
    S191 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S192
{
    public int x; public int y; public int z; public int w;

    public S192 scale(int s)
    {
        S192 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S192 step192(S192 a, S192 b)
{
    S192 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine192(c, b.scale(3)).scale(2);
}

S192 combine192(S192 a, S192 b)
{
    S192 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S193
{
    public int x; public int y; public int z; public int w;

    public S193 scale(int s)
    {
        S193 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S193 step193(S193 a, S193 b)
{
    S193 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine193(c, b.scale(3)).scale(2);
}

S193 combine193(S193 a, S193 b)
{
    S193 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S194
{
    public int x; public int y; public int z; public int w;

    public S194 scale(int s)
    {
        S194 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S194 step194(S194 a, S194 b)
{
    S194 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine194(c, b.scale(3)).scale(2);
}

S194 combine194(S194 a, S194 b)
{
    S194 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S195
{
    public int x; public int y; public int z; public int w;

    public S195 scale(int s)
    {
        S195 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S195 step195(S195 a, S195 b)
{
    S195 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine195(c, b.scale(3)).scale(2);
}

S195 combine195(S195 a, S195 b)
{
    S195 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S196
{
    public int x; public int y; public int z; public int w;

    public S196 scale(int s)
    {
        S196 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S196 step196(S196 a, S196 b)
{
    S196 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine196(c, b.scale(3)).scale(2);
}

S196 combine196(S196 a, S196 b)
{
    S196 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S197
{
    public int x; public int y; public int z; public int w;

    public S197 scale(int s)
    {
        S197 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S197 step197(S197 a, S197 b)
{
    S197 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine197(c, b.scale(3)).scale(2);
}

S197 combine197(S197 a, S197 b)
{
    S197 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S198
{
    public int x; public int y; public int z; public int w;

    public S198 scale(int s)
    {
        S198 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S198 step198(S198 a, S198 b)
{
    S198 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine198(c, b.scale(3)).scale(2);
}

S198 combine198(S198 a, S198 b)
{
    S198 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S199
{
    public int x; public int y; public int z; public int w;

    public S199 scale(int s)
    {
        S199 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S199 step199(S199 a, S199 b)
{
    S199 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine199(c, b.scale(3)).scale(2);
}

S199 combine199(S199 a, S199 b)
{
    S199 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S200
{
    public int x; public int y; public int z; public int w;

    public S200 scale(int s)
    {
        S200 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S200 step200(S200 a, S200 b)
{
    S200 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine200(c, b.scale(3)).scale(2);
}

S200 combine200(S200 a, S200 b)
{
    S200 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S201
{
    public int x; public int y; public int z; public int w;

    public S201 scale(int s)
    {
        S201 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S201 step201(S201 a, S201 b)
{
    S201 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine201(c, b.scale(3)).scale(2);
}

S201 combine201(S201 a, S201 b)
{
    S201 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S202
{
    public int x; public int y; public int z; public int w;

    public S202 scale(int s)
    {
        S202 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S202 step202(S202 a, S202 b)
{
    S202 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine202(c, b.scale(3)).scale(2);
}

S202 combine202(S202 a, S202 b)
{
    S202 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S203
{
    public int x; public int y; public int z; public int w;

    public S203 scale(int s)
    {
        S203 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S203 step203(S203 a, S203 b)
{
    S203 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine203(c, b.scale(3)).scale(2);
}

S203 combine203(S203 a, S203 b)
{
    S203 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S204
{
    public int x; public int y; public int z; public int w;

    public S204 scale(int s)
    {
        S204 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S204 step204(S204 a, S204 b)
{
    S204 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine204(c, b.scale(3)).scale(2);
}

S204 combine204(S204 a, S204 b)
{
    S204 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S205
{
    public int x; public int y; public int z; public int w;

    public S205 scale(int s)
    {
        S205 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S205 step205(S205 a, S205 b)
{
    S205 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine205(c, b.scale(3)).scale(2);
}

S205 combine205(S205 a, S205 b)
{
    S205 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S206
{
    public int x; public int y; public int z; public int w;

    public S206 scale(int s)
    {
        S206 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S206 step206(S206 a, S206 b)
{
    S206 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine206(c, b.scale(3)).scale(2);
}

S206 combine206(S206 a, S206 b)
{
    S206 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S207
{
    public int x; public int y; public int z; public int w;

    public S207 scale(int s)
    {
        S207 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S207 step207(S207 a, S207 b)
{
    S207 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine207(c, b.scale(3)).scale(2);
}

S207 combine207(S207 a, S207 b)
{
    S207 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S208
{
    public int x; public int y; public int z; public int w;

    public S208 scale(int s)
    {
        S208 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S208 step208(S208 a, S208 b)
{
    S208 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine208(c, b.scale(3)).scale(2);
}

S208 combine208(S208 a, S208 b)
{
    S208 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S209
{
    public int x; public int y; public int z; public int w;

    public S209 scale(int s)
    {
        S209 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S209 step209(S209 a, S209 b)
{
    S209 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine209(c, b.scale(3)).scale(2);
}

S209 combine209(S209 a, S209 b)
{
    S209 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S210
{
    public int x; public int y; public int z; public int w;

    public S210 scale(int s)
    {
        S210 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S210 step210(S210 a, S210 b)
{
    S210 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine210(c, b.scale(3)).scale(2);
}

S210 combine210(S210 a, S210 b)
{
    S210 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S211
{
    public int x; public int y; public int z; public int w;

    public S211 scale(int s)
    {
        S211 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S211 step211(S211 a, S211 b)
{
    S211 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine211(c, b.scale(3)).scale(2);
}

S211 combine211(S211 a, S211 b)
{
    S211 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S212
{
    public int x; public int y; public int z; public int w;

    public S212 scale(int s)
    {
        S212 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S212 step212(S212 a, S212 b)
{
    S212 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine212(c, b.scale(3)).scale(2);
}

S212 combine212(S212 a, S212 b)
{
    S212 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S213
{
    public int x; public int y; public int z; public int w;

    public S213 scale(int s)
    {
        S213 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S213 step213(S213 a, S213 b)
{
    S213 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine213(c, b.scale(3)).scale(2);
}

S213 combine213(S213 a, S213 b)
{
    S213 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S214
{
    public int x; public int y; public int z; public int w;

    public S214 scale(int s)
    {
        S214 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S214 step214(S214 a, S214 b)
{
    S214 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine214(c, b.scale(3)).scale(2);
}

S214 combine214(S214 a, S214 b)
{
    S214 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S215
{
    public int x; public int y; public int z; public int w;

    public S215 scale(int s)
    {
        S215 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S215 step215(S215 a, S215 b)
{
    S215 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine215(c, b.scale(3)).scale(2);
}

S215 combine215(S215 a, S215 b)
{
    S215 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S216
{
    public int x; public int y; public int z; public int w;

    public S216 scale(int s)
    {
        S216 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S216 step216(S216 a, S216 b)
{
    S216 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine216(c, b.scale(3)).scale(2);
}

S216 combine216(S216 a, S216 b)
{
    S216 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S217
{
    public int x; public int y; public int z; public int w;

    public S217 scale(int s)
    {
        S217 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S217 step217(S217 a, S217 b)
{
    S217 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine217(c, b.scale(3)).scale(2);
}

S217 combine217(S217 a, S217 b)
{
    S217 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S218
{
    public int x; public int y; public int z; public int w;

    public S218 scale(int s)
    {
        S218 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S218 step218(S218 a, S218 b)
{
    S218 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine218(c, b.scale(3)).scale(2);
}

S218 combine218(S218 a, S218 b)
{
    S218 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S219
{
    public int x; public int y; public int z; public int w;

    public S219 scale(int s)
    {
        S219 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S219 step219(S219 a, S219 b)
{
    S219 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine219(c, b.scale(3)).scale(2);
}

S219 combine219(S219 a, S219 b)
{
    S219 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S220
{
    public int x; public int y; public int z; public int w;

    public S220 scale(int s)
    {
        S220 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S220 step220(S220 a, S220 b)
{
    S220 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine220(c, b.scale(3)).scale(2);
}

S220 combine220(S220 a, S220 b)
{
    S220 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S221
{
    public int x; public int y; public int z; public int w;

    public S221 scale(int s)
    {
        S221 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S221 step221(S221 a, S221 b)
{
    S221 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine221(c, b.scale(3)).scale(2);
}

S221 combine221(S221 a, S221 b)
{
    S221 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S222
{
    public int x; public int y; public int z; public int w;

    public S222 scale(int s)
    {
        S222 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S222 step222(S222 a, S222 b)
{
    S222 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine222(c, b.scale(3)).scale(2);
}

S222 combine222(S222 a, S222 b)
{
    S222 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S223
{
    public int x; public int y; public int z; public int w;

    public S223 scale(int s)
    {
        S223 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S223 step223(S223 a, S223 b)
{
    S223 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine223(c, b.scale(3)).scale(2);
}

S223 combine223(S223 a, S223 b)
{
    S223 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S224
{
    public int x; public int y; public int z; public int w;

    public S224 scale(int s)
    {
        S224 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S224 step224(S224 a, S224 b)
{
    S224 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine224(c, b.scale(3)).scale(2);
}

S224 combine224(S224 a, S224 b)
{
    S224 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S225
{
    public int x; public int y; public int z; public int w;

    public S225 scale(int s)
    {
        S225 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S225 step225(S225 a, S225 b)
{
    S225 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine225(c, b.scale(3)).scale(2);
}

S225 combine225(S225 a, S225 b)
{
    S225 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S226
{
    public int x; public int y; public int z; public int w;

    public S226 scale(int s)
    {
        S226 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S226 step226(S226 a, S226 b)
{
    S226 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine226(c, b.scale(3)).scale(2);
}

S226 combine226(S226 a, S226 b)
{
    S226 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S227
{
    public int x; public int y; public int z; public int w;

    public S227 scale(int s)
    {
        S227 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S227 step227(S227 a, S227 b)
{
    S227 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine227(c, b.scale(3)).scale(2);
}

S227 combine227(S227 a, S227 b)
{
    S227 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S228
{
    public int x; public int y; public int z; public int w;

    public S228 scale(int s)
    {
        S228 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S228 step228(S228 a, S228 b)
{
    S228 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine228(c, b.scale(3)).scale(2);
}

S228 combine228(S228 a, S228 b)
{
    S228 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S229
{
    public int x; public int y; public int z; public int w;

    public S229 scale(int s)
    {
        S229 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S229 step229(S229 a, S229 b)
{
    S229 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine229(c, b.scale(3)).scale(2);
}

S229 combine229(S229 a, S229 b)
{
    S229 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S230
{
    public int x; public int y; public int z; public int w;

    public S230 scale(int s)
    {
        S230 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S230 step230(S230 a, S230 b)
{
    S230 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine230(c, b.scale(3)).scale(2);
}

S230 combine230(S230 a, S230 b)
{
    S230 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S231
{
    public int x; public int y; public int z; public int w;

    public S231 scale(int s)
    {
        S231 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S231 step231(S231 a, S231 b)
{
    S231 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine231(c, b.scale(3)).scale(2);
}

S231 combine231(S231 a, S231 b)
{
    S231 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S232
{
    public int x; public int y; public int z; public int w;

    public S232 scale(int s)
    {
        S232 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S232 step232(S232 a, S232 b)
{
    S232 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine232(c, b.scale(3)).scale(2);
}

S232 combine232(S232 a, S232 b)
{
    S232 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S233
{
    public int x; public int y; public int z; public int w;

    public S233 scale(int s)
    {
        S233 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S233 step233(S233 a, S233 b)
{
    S233 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine233(c, b.scale(3)).scale(2);
}

S233 combine233(S233 a, S233 b)
{
    S233 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S234
{
    public int x; public int y; public int z; public int w;

    public S234 scale(int s)
    {
        S234 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S234 step234(S234 a, S234 b)
{
    S234 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine234(c, b.scale(3)).scale(2);
}

S234 combine234(S234 a, S234 b)
{
    S234 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S235
{
    public int x; public int y; public int z; public int w;

    public S235 scale(int s)
    {
        S235 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S235 step235(S235 a, S235 b)
{
    S235 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine235(c, b.scale(3)).scale(2);
}

S235 combine235(S235 a, S235 b)
{
    S235 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S236
{
    public int x; public int y; public int z; public int w;

    public S236 scale(int s)
    {
        S236 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S236 step236(S236 a, S236 b)
{
    S236 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine236(c, b.scale(3)).scale(2);
}

S236 combine236(S236 a, S236 b)
{
    S236 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S237
{
    public int x; public int y; public int z; public int w;

    public S237 scale(int s)
    {
        S237 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S237 step237(S237 a, S237 b)
{
    S237 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine237(c, b.scale(3)).scale(2);
}

S237 combine237(S237 a, S237 b)
{
    S237 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S238
{
    public int x; public int y; public int z; public int w;

    public S238 scale(int s)
    {
        S238 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S238 step238(S238 a, S238 b)
{
    S238 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine238(c, b.scale(3)).scale(2);
}

S238 combine238(S238 a, S238 b)
{
    S238 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S239
{
    public int x; public int y; public int z; public int w;

    public S239 scale(int s)
    {
        S239 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S239 step239(S239 a, S239 b)
{
    S239 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine239(c, b.scale(3)).scale(2);
}

S239 combine239(S239 a, S239 b)
{
    S239 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S240
{
    public int x; public int y; public int z; public int w;

    public S240 scale(int s)
    {
        S240 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S240 step240(S240 a, S240 b)
{
    S240 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine240(c, b.scale(3)).scale(2);
}

S240 combine240(S240 a, S240 b)
{
    S240 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S241
{
    public int x; public int y; public int z; public int w;

    public S241 scale(int s)
    {
        S241 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S241 step241(S241 a, S241 b)
{
    S241 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine241(c, b.scale(3)).scale(2);
}

S241 combine241(S241 a, S241 b)
{
    S241 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S242
{
    public int x; public int y; public int z; public int w;

    public S242 scale(int s)
    {
        S242 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S242 step242(S242 a, S242 b)
{
    S242 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine242(c, b.scale(3)).scale(2);
}

S242 combine242(S242 a, S242 b)
{
    S242 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S243
{
    public int x; public int y; public int z; public int w;

    public S243 scale(int s)
    {
        S243 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S243 step243(S243 a, S243 b)
{
    S243 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine243(c, b.scale(3)).scale(2);
}

S243 combine243(S243 a, S243 b)
{
    S243 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S244
{
    public int x; public int y; public int z; public int w;

    public S244 scale(int s)
    {
        S244 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S244 step244(S244 a, S244 b)
{
    S244 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine244(c, b.scale(3)).scale(2);
}

S244 combine244(S244 a, S244 b)
{
    S244 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S245
{
    public int x; public int y; public int z; public int w;

    public S245 scale(int s)
    {
        S245 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S245 step245(S245 a, S245 b)
{
    S245 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine245(c, b.scale(3)).scale(2);
}

S245 combine245(S245 a, S245 b)
{
    S245 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S246
{
    public int x; public int y; public int z; public int w;

    public S246 scale(int s)
    {
        S246 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S246 step246(S246 a, S246 b)
{
    S246 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine246(c, b.scale(3)).scale(2);
}

S246 combine246(S246 a, S246 b)
{
    S246 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S247
{
    public int x; public int y; public int z; public int w;

    public S247 scale(int s)
    {
        S247 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S247 step247(S247 a, S247 b)
{
    S247 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine247(c, b.scale(3)).scale(2);
}

S247 combine247(S247 a, S247 b)
{
    S247 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S248
{
    public int x; public int y; public int z; public int w;

    public S248 scale(int s)
    {
        S248 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S248 step248(S248 a, S248 b)
{
    S248 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine248(c, b.scale(3)).scale(2);
}

S248 combine248(S248 a, S248 b)
{
    S248 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S249
{
    public int x; public int y; public int z; public int w;

    public S249 scale(int s)
    {
        S249 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S249 step249(S249 a, S249 b)
{
    S249 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine249(c, b.scale(3)).scale(2);
}

S249 combine249(S249 a, S249 b)
{
    S249 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S250
{
    public int x; public int y; public int z; public int w;

    public S250 scale(int s)
    {
        S250 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S250 step250(S250 a, S250 b)
{
    S250 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine250(c, b.scale(3)).scale(2);
}

S250 combine250(S250 a, S250 b)
{
    S250 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S251
{
    public int x; public int y; public int z; public int w;

    public S251 scale(int s)
    {
        S251 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S251 step251(S251 a, S251 b)
{
    S251 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine251(c, b.scale(3)).scale(2);
}

S251 combine251(S251 a, S251 b)
{
    S251 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S252
{
    public int x; public int y; public int z; public int w;

    public S252 scale(int s)
    {
        S252 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S252 step252(S252 a, S252 b)
{
    S252 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine252(c, b.scale(3)).scale(2);
}

S252 combine252(S252 a, S252 b)
{
    S252 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S253
{
    public int x; public int y; public int z; public int w;

    public S253 scale(int s)
    {
        S253 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S253 step253(S253 a, S253 b)
{
    S253 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine253(c, b.scale(3)).scale(2);
}

S253 combine253(S253 a, S253 b)
{
    S253 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S254
{
    public int x; public int y; public int z; public int w;

    public S254 scale(int s)
    {
        S254 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S254 step254(S254 a, S254 b)
{
    S254 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine254(c, b.scale(3)).scale(2);
}

S254 combine254(S254 a, S254 b)
{
    S254 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S255
{
    public int x; public int y; public int z; public int w;

    public S255 scale(int s)
    {
        S255 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S255 step255(S255 a, S255 b)
{
    S255 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine255(c, b.scale(3)).scale(2);
}

S255 combine255(S255 a, S255 b)
{
    S255 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S256
{
    public int x; public int y; public int z; public int w;

    public S256 scale(int s)
    {
        S256 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S256 step256(S256 a, S256 b)
{
    S256 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine256(c, b.scale(3)).scale(2);
}

S256 combine256(S256 a, S256 b)
{
    S256 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S257
{
    public int x; public int y; public int z; public int w;

    public S257 scale(int s)
    {
        S257 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S257 step257(S257 a, S257 b)
{
    S257 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine257(c, b.scale(3)).scale(2);
}

S257 combine257(S257 a, S257 b)
{
    S257 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S258
{
    public int x; public int y; public int z; public int w;

    public S258 scale(int s)
    {
        S258 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S258 step258(S258 a, S258 b)
{
    S258 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine258(c, b.scale(3)).scale(2);
}

S258 combine258(S258 a, S258 b)
{
    S258 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S259
{
    public int x; public int y; public int z; public int w;

    public S259 scale(int s)
    {
        S259 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S259 step259(S259 a, S259 b)
{
    S259 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine259(c, b.scale(3)).scale(2);
}

S259 combine259(S259 a, S259 b)
{
    S259 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S260
{
    public int x; public int y; public int z; public int w;

    public S260 scale(int s)
    {
        S260 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S260 step260(S260 a, S260 b)
{
    S260 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine260(c, b.scale(3)).scale(2);
}

S260 combine260(S260 a, S260 b)
{
    S260 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S261
{
    public int x; public int y; public int z; public int w;

    public S261 scale(int s)
    {
        S261 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S261 step261(S261 a, S261 b)
{
    S261 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine261(c, b.scale(3)).scale(2);
}

S261 combine261(S261 a, S261 b)
{
    S261 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S262
{
    public int x; public int y; public int z; public int w;

    public S262 scale(int s)
    {
        S262 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S262 step262(S262 a, S262 b)
{
    S262 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine262(c, b.scale(3)).scale(2);
}

S262 combine262(S262 a, S262 b)
{
    S262 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S263
{
    public int x; public int y; public int z; public int w;

    public S263 scale(int s)
    {
        S263 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S263 step263(S263 a, S263 b)
{
    S263 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine263(c, b.scale(3)).scale(2);
}

S263 combine263(S263 a, S263 b)
{
    S263 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S264
{
    public int x; public int y; public int z; public int w;

    public S264 scale(int s)
    {
        S264 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S264 step264(S264 a, S264 b)
{
    S264 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine264(c, b.scale(3)).scale(2);
}

S264 combine264(S264 a, S264 b)
{
    S264 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S265
{
    public int x; public int y; public int z; public int w;

    public S265 scale(int s)
    {
        S265 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S265 step265(S265 a, S265 b)
{
    S265 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine265(c, b.scale(3)).scale(2);
}

S265 combine265(S265 a, S265 b)
{
    S265 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S266
{
    public int x; public int y; public int z; public int w;

    public S266 scale(int s)
    {
        S266 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S266 step266(S266 a, S266 b)
{
    S266 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine266(c, b.scale(3)).scale(2);
}

S266 combine266(S266 a, S266 b)
{
    S266 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S267
{
    public int x; public int y; public int z; public int w;

    public S267 scale(int s)
    {
        S267 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S267 step267(S267 a, S267 b)
{
    S267 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine267(c, b.scale(3)).scale(2);
}

S267 combine267(S267 a, S267 b)
{
    S267 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S268
{
    public int x; public int y; public int z; public int w;

    public S268 scale(int s)
    {
        S268 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S268 step268(S268 a, S268 b)
{
    S268 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine268(c, b.scale(3)).scale(2);
}

S268 combine268(S268 a, S268 b)
{
    S268 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S269
{
    public int x; public int y; public int z; public int w;

    public S269 scale(int s)
    {
        S269 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S269 step269(S269 a, S269 b)
{
    S269 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine269(c, b.scale(3)).scale(2);
}

S269 combine269(S269 a, S269 b)
{
    S269 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S270
{
    public int x; public int y; public int z; public int w;

    public S270 scale(int s)
    {
        S270 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S270 step270(S270 a, S270 b)
{
    S270 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine270(c, b.scale(3)).scale(2);
}

S270 combine270(S270 a, S270 b)
{
    S270 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S271
{
    public int x; public int y; public int z; public int w;

    public S271 scale(int s)
    {
        S271 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S271 step271(S271 a, S271 b)
{
    S271 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine271(c, b.scale(3)).scale(2);
}

S271 combine271(S271 a, S271 b)
{
    S271 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S272
{
    public int x; public int y; public int z; public int w;

    public S272 scale(int s)
    {
        S272 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S272 step272(S272 a, S272 b)
{
    S272 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine272(c, b.scale(3)).scale(2);
}

S272 combine272(S272 a, S272 b)
{
    S272 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S273
{
    public int x; public int y; public int z; public int w;

    public S273 scale(int s)
    {
        S273 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S273 step273(S273 a, S273 b)
{
    S273 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine273(c, b.scale(3)).scale(2);
}

S273 combine273(S273 a, S273 b)
{
    S273 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S274
{
    public int x; public int y; public int z; public int w;

    public S274 scale(int s)
    {
        S274 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S274 step274(S274 a, S274 b)
{
    S274 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine274(c, b.scale(3)).scale(2);
}

S274 combine274(S274 a, S274 b)
{
    S274 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S275
{
    public int x; public int y; public int z; public int w;

    public S275 scale(int s)
    {
        S275 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S275 step275(S275 a, S275 b)
{
    S275 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine275(c, b.scale(3)).scale(2);
}

S275 combine275(S275 a, S275 b)
{
    S275 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S276
{
    public int x; public int y; public int z; public int w;

    public S276 scale(int s)
    {
        S276 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S276 step276(S276 a, S276 b)
{
    S276 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine276(c, b.scale(3)).scale(2);
}

S276 combine276(S276 a, S276 b)
{
    S276 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S277
{
    public int x; public int y; public int z; public int w;

    public S277 scale(int s)
    {
        S277 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S277 step277(S277 a, S277 b)
{
    S277 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine277(c, b.scale(3)).scale(2);
}

S277 combine277(S277 a, S277 b)
{
    S277 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S278
{
    public int x; public int y; public int z; public int w;

    public S278 scale(int s)
    {
        S278 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S278 step278(S278 a, S278 b)
{
    S278 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine278(c, b.scale(3)).scale(2);
}

S278 combine278(S278 a, S278 b)
{
    S278 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S279
{
    public int x; public int y; public int z; public int w;

    public S279 scale(int s)
    {
        S279 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S279 step279(S279 a, S279 b)
{
    S279 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine279(c, b.scale(3)).scale(2);
}

S279 combine279(S279 a, S279 b)
{
    S279 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S280
{
    public int x; public int y; public int z; public int w;

    public S280 scale(int s)
    {
        S280 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S280 step280(S280 a, S280 b)
{
    S280 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine280(c, b.scale(3)).scale(2);
}

S280 combine280(S280 a, S280 b)
{
    S280 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S281
{
    public int x; public int y; public int z; public int w;

    public S281 scale(int s)
    {
        S281 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S281 step281(S281 a, S281 b)
{
    S281 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine281(c, b.scale(3)).scale(2);
}

S281 combine281(S281 a, S281 b)
{
    S281 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S282
{
    public int x; public int y; public int z; public int w;

    public S282 scale(int s)
    {
        S282 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S282 step282(S282 a, S282 b)
{
    S282 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine282(c, b.scale(3)).scale(2);
}

S282 combine282(S282 a, S282 b)
{
    S282 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S283
{
    public int x; public int y; public int z; public int w;

    public S283 scale(int s)
    {
        S283 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S283 step283(S283 a, S283 b)
{
    S283 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine283(c, b.scale(3)).scale(2);
}

S283 combine283(S283 a, S283 b)
{
    S283 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S284
{
    public int x; public int y; public int z; public int w;

    public S284 scale(int s)
    {
        S284 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S284 step284(S284 a, S284 b)
{
    S284 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine284(c, b.scale(3)).scale(2);
}

S284 combine284(S284 a, S284 b)
{
    S284 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S285
{
    public int x; public int y; public int z; public int w;

    public S285 scale(int s)
    {
        S285 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S285 step285(S285 a, S285 b)
{
    S285 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine285(c, b.scale(3)).scale(2);
}

S285 combine285(S285 a, S285 b)
{
    S285 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S286
{
    public int x; public int y; public int z; public int w;

    public S286 scale(int s)
    {
        S286 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S286 step286(S286 a, S286 b)
{
    S286 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine286(c, b.scale(3)).scale(2);
}

S286 combine286(S286 a, S286 b)
{
    S286 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S287
{
    public int x; public int y; public int z; public int w;

    public S287 scale(int s)
    {
        S287 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S287 step287(S287 a, S287 b)
{
    S287 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine287(c, b.scale(3)).scale(2);
}

S287 combine287(S287 a, S287 b)
{
    S287 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S288
{
    public int x; public int y; public int z; public int w;

    public S288 scale(int s)
    {
        S288 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S288 step288(S288 a, S288 b)
{
    S288 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine288(c, b.scale(3)).scale(2);
}

S288 combine288(S288 a, S288 b)
{
    S288 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S289
{
    public int x; public int y; public int z; public int w;

    public S289 scale(int s)
    {
        S289 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S289 step289(S289 a, S289 b)
{
    S289 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine289(c, b.scale(3)).scale(2);
}

S289 combine289(S289 a, S289 b)
{
    S289 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S290
{
    public int x; public int y; public int z; public int w;

    public S290 scale(int s)
    {
        S290 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S290 step290(S290 a, S290 b)
{
    S290 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine290(c, b.scale(3)).scale(2);
}

S290 combine290(S290 a, S290 b)
{
    S290 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S291
{
    public int x; public int y; public int z; public int w;

    public S291 scale(int s)
    {
        S291 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S291 step291(S291 a, S291 b)
{
    S291 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine291(c, b.scale(3)).scale(2);
}

S291 combine291(S291 a, S291 b)
{
    S291 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S292
{
    public int x; public int y; public int z; public int w;

    public S292 scale(int s)
    {
        S292 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S292 step292(S292 a, S292 b)
{
    S292 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine292(c, b.scale(3)).scale(2);
}

S292 combine292(S292 a, S292 b)
{
    S292 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S293
{
    public int x; public int y; public int z; public int w;

    public S293 scale(int s)
    {
        S293 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S293 step293(S293 a, S293 b)
{
    S293 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine293(c, b.scale(3)).scale(2);
}

S293 combine293(S293 a, S293 b)
{
    S293 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S294
{
    public int x; public int y; public int z; public int w;

    public S294 scale(int s)
    {
        S294 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S294 step294(S294 a, S294 b)
{
    S294 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine294(c, b.scale(3)).scale(2);
}

S294 combine294(S294 a, S294 b)
{
    S294 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S295
{
    public int x; public int y; public int z; public int w;

    public S295 scale(int s)
    {
        S295 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S295 step295(S295 a, S295 b)
{
    S295 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine295(c, b.scale(3)).scale(2);
}

S295 combine295(S295 a, S295 b)
{
    S295 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S296
{
    public int x; public int y; public int z; public int w;

    public S296 scale(int s)
    {
        S296 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S296 step296(S296 a, S296 b)
{
    S296 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine296(c, b.scale(3)).scale(2);
}

S296 combine296(S296 a, S296 b)
{
    S296 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S297
{
    public int x; public int y; public int z; public int w;

    public S297 scale(int s)
    {
        S297 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S297 step297(S297 a, S297 b)
{
    S297 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine297(c, b.scale(3)).scale(2);
}

S297 combine297(S297 a, S297 b)
{
    S297 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S298
{
    public int x; public int y; public int z; public int w;

    public S298 scale(int s)
    {
        S298 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S298 step298(S298 a, S298 b)
{
    S298 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine298(c, b.scale(3)).scale(2);
}

S298 combine298(S298 a, S298 b)
{
    S298 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S299
{
    public int x; public int y; public int z; public int w;

    public S299 scale(int s)
    {
        S299 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S299 step299(S299 a, S299 b)
{
    S299 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine299(c, b.scale(3)).scale(2);
}

S299 combine299(S299 a, S299 b)
{
    S299 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S300
{
    public int x; public int y; public int z; public int w;

    public S300 scale(int s)
    {
        S300 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S300 step300(S300 a, S300 b)
{
    S300 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine300(c, b.scale(3)).scale(2);
}

S300 combine300(S300 a, S300 b)
{
    S300 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S301
{
    public int x; public int y; public int z; public int w;

    public S301 scale(int s)
    {
        S301 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S301 step301(S301 a, S301 b)
{
    S301 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine301(c, b.scale(3)).scale(2);
}

S301 combine301(S301 a, S301 b)
{
    S301 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S302
{
    public int x; public int y; public int z; public int w;

    public S302 scale(int s)
    {
        S302 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S302 step302(S302 a, S302 b)
{
    S302 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine302(c, b.scale(3)).scale(2);
}

S302 combine302(S302 a, S302 b)
{
    S302 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S303
{
    public int x; public int y; public int z; public int w;

    public S303 scale(int s)
    {
        S303 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S303 step303(S303 a, S303 b)
{
    S303 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine303(c, b.scale(3)).scale(2);
}

S303 combine303(S303 a, S303 b)
{
    S303 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S304
{
    public int x; public int y; public int z; public int w;

    public S304 scale(int s)
    {
        S304 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S304 step304(S304 a, S304 b)
{
    S304 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine304(c, b.scale(3)).scale(2);
}

S304 combine304(S304 a, S304 b)
{
    S304 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S305
{
    public int x; public int y; public int z; public int w;

    public S305 scale(int s)
    {
        S305 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S305 step305(S305 a, S305 b)
{
    S305 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine305(c, b.scale(3)).scale(2);
}

S305 combine305(S305 a, S305 b)
{
    S305 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S306
{
    public int x; public int y; public int z; public int w;

    public S306 scale(int s)
    {
        S306 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S306 step306(S306 a, S306 b)
{
    S306 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine306(c, b.scale(3)).scale(2);
}

S306 combine306(S306 a, S306 b)
{
    S306 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S307
{
    public int x; public int y; public int z; public int w;

    public S307 scale(int s)
    {
        S307 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S307 step307(S307 a, S307 b)
{
    S307 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine307(c, b.scale(3)).scale(2);
}

S307 combine307(S307 a, S307 b)
{
    S307 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S308
{
    public int x; public int y; public int z; public int w;

    public S308 scale(int s)
    {
        S308 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S308 step308(S308 a, S308 b)
{
    S308 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine308(c, b.scale(3)).scale(2);
}

S308 combine308(S308 a, S308 b)
{
    S308 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S309
{
    public int x; public int y; public int z; public int w;

    public S309 scale(int s)
    {
        S309 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S309 step309(S309 a, S309 b)
{
    S309 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine309(c, b.scale(3)).scale(2);
}

S309 combine309(S309 a, S309 b)
{
    S309 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S310
{
    public int x; public int y; public int z; public int w;

    public S310 scale(int s)
    {
        S310 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S310 step310(S310 a, S310 b)
{
    S310 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine310(c, b.scale(3)).scale(2);
}

S310 combine310(S310 a, S310 b)
{
    S310 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S311
{
    public int x; public int y; public int z; public int w;

    public S311 scale(int s)
    {
        S311 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S311 step311(S311 a, S311 b)
{
    S311 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine311(c, b.scale(3)).scale(2);
}

S311 combine311(S311 a, S311 b)
{
    S311 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S312
{
    public int x; public int y; public int z; public int w;

    public S312 scale(int s)
    {
        S312 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S312 step312(S312 a, S312 b)
{
    S312 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine312(c, b.scale(3)).scale(2);
}

S312 combine312(S312 a, S312 b)
{
    S312 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S313
{
    public int x; public int y; public int z; public int w;

    public S313 scale(int s)
    {
        S313 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S313 step313(S313 a, S313 b)
{
    S313 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine313(c, b.scale(3)).scale(2);
}

S313 combine313(S313 a, S313 b)
{
    S313 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S314
{
    public int x; public int y; public int z; public int w;

    public S314 scale(int s)
    {
        S314 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S314 step314(S314 a, S314 b)
{
    S314 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine314(c, b.scale(3)).scale(2);
}

S314 combine314(S314 a, S314 b)
{
    S314 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S315
{
    public int x; public int y; public int z; public int w;

    public S315 scale(int s)
    {
        S315 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S315 step315(S315 a, S315 b)
{
    S315 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine315(c, b.scale(3)).scale(2);
}

S315 combine315(S315 a, S315 b)
{
    S315 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S316
{
    public int x; public int y; public int z; public int w;

    public S316 scale(int s)
    {
        S316 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S316 step316(S316 a, S316 b)
{
    S316 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine316(c, b.scale(3)).scale(2);
}

S316 combine316(S316 a, S316 b)
{
    S316 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S317
{
    public int x; public int y; public int z; public int w;

    public S317 scale(int s)
    {
        S317 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S317 step317(S317 a, S317 b)
{
    S317 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine317(c, b.scale(3)).scale(2);
}

S317 combine317(S317 a, S317 b)
{
    S317 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S318
{
    public int x; public int y; public int z; public int w;

    public S318 scale(int s)
    {
        S318 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S318 step318(S318 a, S318 b)
{
    S318 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine318(c, b.scale(3)).scale(2);
}

S318 combine318(S318 a, S318 b)
{
    S318 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S319
{
    public int x; public int y; public int z; public int w;

    public S319 scale(int s)
    {
        S319 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S319 step319(S319 a, S319 b)
{
    S319 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine319(c, b.scale(3)).scale(2);
}

S319 combine319(S319 a, S319 b)
{
    S319 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S320
{
    public int x; public int y; public int z; public int w;

    public S320 scale(int s)
    {
        S320 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S320 step320(S320 a, S320 b)
{
    S320 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine320(c, b.scale(3)).scale(2);
}

S320 combine320(S320 a, S320 b)
{
    S320 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S321
{
    public int x; public int y; public int z; public int w;

    public S321 scale(int s)
    {
        S321 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S321 step321(S321 a, S321 b)
{
    S321 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine321(c, b.scale(3)).scale(2);
}

S321 combine321(S321 a, S321 b)
{
    S321 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S322
{
    public int x; public int y; public int z; public int w;

    public S322 scale(int s)
    {
        S322 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S322 step322(S322 a, S322 b)
{
    S322 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine322(c, b.scale(3)).scale(2);
}

S322 combine322(S322 a, S322 b)
{
    S322 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S323
{
    public int x; public int y; public int z; public int w;

    public S323 scale(int s)
    {
        S323 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S323 step323(S323 a, S323 b)
{
    S323 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine323(c, b.scale(3)).scale(2);
}

S323 combine323(S323 a, S323 b)
{
    S323 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S324
{
    public int x; public int y; public int z; public int w;

    public S324 scale(int s)
    {
        S324 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S324 step324(S324 a, S324 b)
{
    S324 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine324(c, b.scale(3)).scale(2);
}

S324 combine324(S324 a, S324 b)
{
    S324 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S325
{
    public int x; public int y; public int z; public int w;

    public S325 scale(int s)
    {
        S325 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S325 step325(S325 a, S325 b)
{
    S325 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine325(c, b.scale(3)).scale(2);
}

S325 combine325(S325 a, S325 b)
{
    S325 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S326
{
    public int x; public int y; public int z; public int w;

    public S326 scale(int s)
    {
        S326 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S326 step326(S326 a, S326 b)
{
    S326 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine326(c, b.scale(3)).scale(2);
}

S326 combine326(S326 a, S326 b)
{
    S326 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S327
{
    public int x; public int y; public int z; public int w;

    public S327 scale(int s)
    {
        S327 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S327 step327(S327 a, S327 b)
{
    S327 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine327(c, b.scale(3)).scale(2);
}

S327 combine327(S327 a, S327 b)
{
    S327 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S328
{
    public int x; public int y; public int z; public int w;

    public S328 scale(int s)
    {
        S328 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S328 step328(S328 a, S328 b)
{
    S328 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine328(c, b.scale(3)).scale(2);
}

S328 combine328(S328 a, S328 b)
{
    S328 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S329
{
    public int x; public int y; public int z; public int w;

    public S329 scale(int s)
    {
        S329 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S329 step329(S329 a, S329 b)
{
    S329 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine329(c, b.scale(3)).scale(2);
}

S329 combine329(S329 a, S329 b)
{
    S329 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S330
{
    public int x; public int y; public int z; public int w;

    public S330 scale(int s)
    {
        S330 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S330 step330(S330 a, S330 b)
{
    S330 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine330(c, b.scale(3)).scale(2);
}

S330 combine330(S330 a, S330 b)
{
    S330 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S331
{
    public int x; public int y; public int z; public int w;

    public S331 scale(int s)
    {
        S331 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S331 step331(S331 a, S331 b)
{
    S331 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine331(c, b.scale(3)).scale(2);
}

S331 combine331(S331 a, S331 b)
{
    S331 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S332
{
    public int x; public int y; public int z; public int w;

    public S332 scale(int s)
    {
        S332 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S332 step332(S332 a, S332 b)
{
    S332 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine332(c, b.scale(3)).scale(2);
}

S332 combine332(S332 a, S332 b)
{
    S332 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S333
{
    public int x; public int y; public int z; public int w;

    public S333 scale(int s)
    {
        S333 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S333 step333(S333 a, S333 b)
{
    S333 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine333(c, b.scale(3)).scale(2);
}

S333 combine333(S333 a, S333 b)
{
    S333 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S334
{
    public int x; public int y; public int z; public int w;

    public S334 scale(int s)
    {
        S334 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S334 step334(S334 a, S334 b)
{
    S334 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine334(c, b.scale(3)).scale(2);
}

S334 combine334(S334 a, S334 b)
{
    S334 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S335
{
    public int x; public int y; public int z; public int w;

    public S335 scale(int s)
    {
        S335 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S335 step335(S335 a, S335 b)
{
    S335 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine335(c, b.scale(3)).scale(2);
}

S335 combine335(S335 a, S335 b)
{
    S335 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S336
{
    public int x; public int y; public int z; public int w;

    public S336 scale(int s)
    {
        S336 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S336 step336(S336 a, S336 b)
{
    S336 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine336(c, b.scale(3)).scale(2);
}

S336 combine336(S336 a, S336 b)
{
    S336 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S337
{
    public int x; public int y; public int z; public int w;

    public S337 scale(int s)
    {
        S337 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S337 step337(S337 a, S337 b)
{
    S337 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine337(c, b.scale(3)).scale(2);
}

S337 combine337(S337 a, S337 b)
{
    S337 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S338
{
    public int x; public int y; public int z; public int w;

    public S338 scale(int s)
    {
        S338 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S338 step338(S338 a, S338 b)
{
    S338 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine338(c, b.scale(3)).scale(2);
}

S338 combine338(S338 a, S338 b)
{
    S338 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S339
{
    public int x; public int y; public int z; public int w;

    public S339 scale(int s)
    {
        S339 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S339 step339(S339 a, S339 b)
{
    S339 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine339(c, b.scale(3)).scale(2);
}

S339 combine339(S339 a, S339 b)
{
    S339 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S340
{
    public int x; public int y; public int z; public int w;

    public S340 scale(int s)
    {
        S340 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S340 step340(S340 a, S340 b)
{
    S340 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine340(c, b.scale(3)).scale(2);
}

S340 combine340(S340 a, S340 b)
{
    S340 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S341
{
    public int x; public int y; public int z; public int w;

    public S341 scale(int s)
    {
        S341 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S341 step341(S341 a, S341 b)
{
    S341 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine341(c, b.scale(3)).scale(2);
}

S341 combine341(S341 a, S341 b)
{
    S341 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S342
{
    public int x; public int y; public int z; public int w;

    public S342 scale(int s)
    {
        S342 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S342 step342(S342 a, S342 b)
{
    S342 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine342(c, b.scale(3)).scale(2);
}

S342 combine342(S342 a, S342 b)
{
    S342 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S343
{
    public int x; public int y; public int z; public int w;

    public S343 scale(int s)
    {
        S343 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S343 step343(S343 a, S343 b)
{
    S343 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine343(c, b.scale(3)).scale(2);
}

S343 combine343(S343 a, S343 b)
{
    S343 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S344
{
    public int x; public int y; public int z; public int w;

    public S344 scale(int s)
    {
        S344 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S344 step344(S344 a, S344 b)
{
    S344 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine344(c, b.scale(3)).scale(2);
}

S344 combine344(S344 a, S344 b)
{
    S344 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S345
{
    public int x; public int y; public int z; public int w;

    public S345 scale(int s)
    {
        S345 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S345 step345(S345 a, S345 b)
{
    S345 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine345(c, b.scale(3)).scale(2);
}

S345 combine345(S345 a, S345 b)
{
    S345 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S346
{
    public int x; public int y; public int z; public int w;

    public S346 scale(int s)
    {
        S346 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S346 step346(S346 a, S346 b)
{
    S346 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine346(c, b.scale(3)).scale(2);
}

S346 combine346(S346 a, S346 b)
{
    S346 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S347
{
    public int x; public int y; public int z; public int w;

    public S347 scale(int s)
    {
        S347 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S347 step347(S347 a, S347 b)
{
    S347 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine347(c, b.scale(3)).scale(2);
}

S347 combine347(S347 a, S347 b)
{
    S347 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S348
{
    public int x; public int y; public int z; public int w;

    public S348 scale(int s)
    {
        S348 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S348 step348(S348 a, S348 b)
{
    S348 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine348(c, b.scale(3)).scale(2);
}

S348 combine348(S348 a, S348 b)
{
    S348 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S349
{
    public int x; public int y; public int z; public int w;

    public S349 scale(int s)
    {
        S349 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S349 step349(S349 a, S349 b)
{
    S349 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine349(c, b.scale(3)).scale(2);
}

S349 combine349(S349 a, S349 b)
{
    S349 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S350
{
    public int x; public int y; public int z; public int w;

    public S350 scale(int s)
    {
        S350 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S350 step350(S350 a, S350 b)
{
    S350 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine350(c, b.scale(3)).scale(2);
}

S350 combine350(S350 a, S350 b)
{
    S350 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S351
{
    public int x; public int y; public int z; public int w;

    public S351 scale(int s)
    {
        S351 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S351 step351(S351 a, S351 b)
{
    S351 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine351(c, b.scale(3)).scale(2);
}

S351 combine351(S351 a, S351 b)
{
    S351 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S352
{
    public int x; public int y; public int z; public int w;

    public S352 scale(int s)
    {
        S352 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S352 step352(S352 a, S352 b)
{
    S352 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine352(c, b.scale(3)).scale(2);
}

S352 combine352(S352 a, S352 b)
{
    S352 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S353
{
    public int x; public int y; public int z; public int w;

    public S353 scale(int s)
    {
        S353 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S353 step353(S353 a, S353 b)
{
    S353 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine353(c, b.scale(3)).scale(2);
}

S353 combine353(S353 a, S353 b)
{
    S353 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S354
{
    public int x; public int y; public int z; public int w;

    public S354 scale(int s)
    {
        S354 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S354 step354(S354 a, S354 b)
{
    S354 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine354(c, b.scale(3)).scale(2);
}

S354 combine354(S354 a, S354 b)
{
    S354 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S355
{
    public int x; public int y; public int z; public int w;

    public S355 scale(int s)
    {
        S355 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S355 step355(S355 a, S355 b)
{
    S355 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine355(c, b.scale(3)).scale(2);
}

S355 combine355(S355 a, S355 b)
{
    S355 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S356
{
    public int x; public int y; public int z; public int w;

    public S356 scale(int s)
    {
        S356 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S356 step356(S356 a, S356 b)
{
    S356 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine356(c, b.scale(3)).scale(2);
}

S356 combine356(S356 a, S356 b)
{
    S356 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S357
{
    public int x; public int y; public int z; public int w;

    public S357 scale(int s)
    {
        S357 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S357 step357(S357 a, S357 b)
{
    S357 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine357(c, b.scale(3)).scale(2);
}

S357 combine357(S357 a, S357 b)
{
    S357 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S358
{
    public int x; public int y; public int z; public int w;

    public S358 scale(int s)
    {
        S358 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S358 step358(S358 a, S358 b)
{
    S358 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine358(c, b.scale(3)).scale(2);
}

S358 combine358(S358 a, S358 b)
{
    S358 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S359
{
    public int x; public int y; public int z; public int w;

    public S359 scale(int s)
    {
        S359 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S359 step359(S359 a, S359 b)
{
    S359 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine359(c, b.scale(3)).scale(2);
}

S359 combine359(S359 a, S359 b)
{
    S359 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S360
{
    public int x; public int y; public int z; public int w;

    public S360 scale(int s)
    {
        S360 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S360 step360(S360 a, S360 b)
{
    S360 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine360(c, b.scale(3)).scale(2);
}

S360 combine360(S360 a, S360 b)
{
    S360 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S361
{
    public int x; public int y; public int z; public int w;

    public S361 scale(int s)
    {
        S361 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S361 step361(S361 a, S361 b)
{
    S361 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine361(c, b.scale(3)).scale(2);
}

S361 combine361(S361 a, S361 b)
{
    S361 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S362
{
    public int x; public int y; public int z; public int w;

    public S362 scale(int s)
    {
        S362 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S362 step362(S362 a, S362 b)
{
    S362 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine362(c, b.scale(3)).scale(2);
}

S362 combine362(S362 a, S362 b)
{
    S362 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S363
{
    public int x; public int y; public int z; public int w;

    public S363 scale(int s)
    {
        S363 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S363 step363(S363 a, S363 b)
{
    S363 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine363(c, b.scale(3)).scale(2);
}

S363 combine363(S363 a, S363 b)
{
    S363 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S364
{
    public int x; public int y; public int z; public int w;

    public S364 scale(int s)
    {
        S364 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S364 step364(S364 a, S364 b)
{
    S364 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine364(c, b.scale(3)).scale(2);
}

S364 combine364(S364 a, S364 b)
{
    S364 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S365
{
    public int x; public int y; public int z; public int w;

    public S365 scale(int s)
    {
        S365 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S365 step365(S365 a, S365 b)
{
    S365 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine365(c, b.scale(3)).scale(2);
}

S365 combine365(S365 a, S365 b)
{
    S365 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S366
{
    public int x; public int y; public int z; public int w;

    public S366 scale(int s)
    {
        S366 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S366 step366(S366 a, S366 b)
{
    S366 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine366(c, b.scale(3)).scale(2);
}

S366 combine366(S366 a, S366 b)
{
    S366 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S367
{
    public int x; public int y; public int z; public int w;

    public S367 scale(int s)
    {
        S367 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S367 step367(S367 a, S367 b)
{
    S367 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine367(c, b.scale(3)).scale(2);
}

S367 combine367(S367 a, S367 b)
{
    S367 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S368
{
    public int x; public int y; public int z; public int w;

    public S368 scale(int s)
    {
        S368 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S368 step368(S368 a, S368 b)
{
    S368 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine368(c, b.scale(3)).scale(2);
}

S368 combine368(S368 a, S368 b)
{
    S368 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S369
{
    public int x; public int y; public int z; public int w;

    public S369 scale(int s)
    {
        S369 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S369 step369(S369 a, S369 b)
{
    S369 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine369(c, b.scale(3)).scale(2);
}

S369 combine369(S369 a, S369 b)
{
    S369 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S370
{
    public int x; public int y; public int z; public int w;

    public S370 scale(int s)
    {
        S370 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S370 step370(S370 a, S370 b)
{
    S370 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine370(c, b.scale(3)).scale(2);
}

S370 combine370(S370 a, S370 b)
{
    S370 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S371
{
    public int x; public int y; public int z; public int w;

    public S371 scale(int s)
    {
        S371 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S371 step371(S371 a, S371 b)
{
    S371 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine371(c, b.scale(3)).scale(2);
}

S371 combine371(S371 a, S371 b)
{
    S371 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S372
{
    public int x; public int y; public int z; public int w;

    public S372 scale(int s)
    {
        S372 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S372 step372(S372 a, S372 b)
{
    S372 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine372(c, b.scale(3)).scale(2);
}

S372 combine372(S372 a, S372 b)
{
    S372 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S373
{
    public int x; public int y; public int z; public int w;

    public S373 scale(int s)
    {
        S373 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S373 step373(S373 a, S373 b)
{
    S373 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine373(c, b.scale(3)).scale(2);
}

S373 combine373(S373 a, S373 b)
{
    S373 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S374
{
    public int x; public int y; public int z; public int w;

    public S374 scale(int s)
    {
        S374 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S374 step374(S374 a, S374 b)
{
    S374 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine374(c, b.scale(3)).scale(2);
}

S374 combine374(S374 a, S374 b)
{
    S374 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S375
{
    public int x; public int y; public int z; public int w;

    public S375 scale(int s)
    {
        S375 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S375 step375(S375 a, S375 b)
{
    S375 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine375(c, b.scale(3)).scale(2);
}

S375 combine375(S375 a, S375 b)
{
    S375 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S376
{
    public int x; public int y; public int z; public int w;

    public S376 scale(int s)
    {
        S376 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S376 step376(S376 a, S376 b)
{
    S376 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine376(c, b.scale(3)).scale(2);
}

S376 combine376(S376 a, S376 b)
{
    S376 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S377
{
    public int x; public int y; public int z; public int w;

    public S377 scale(int s)
    {
        S377 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S377 step377(S377 a, S377 b)
{
    S377 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine377(c, b.scale(3)).scale(2);
}

S377 combine377(S377 a, S377 b)
{
    S377 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S378
{
    public int x; public int y; public int z; public int w;

    public S378 scale(int s)
    {
        S378 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S378 step378(S378 a, S378 b)
{
    S378 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine378(c, b.scale(3)).scale(2);
}

S378 combine378(S378 a, S378 b)
{
    S378 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S379
{
    public int x; public int y; public int z; public int w;

    public S379 scale(int s)
    {
        S379 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S379 step379(S379 a, S379 b)
{
    S379 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine379(c, b.scale(3)).scale(2);
}

S379 combine379(S379 a, S379 b)
{
    S379 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S380
{
    public int x; public int y; public int z; public int w;

    public S380 scale(int s)
    {
        S380 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S380 step380(S380 a, S380 b)
{
    S380 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine380(c, b.scale(3)).scale(2);
}

S380 combine380(S380 a, S380 b)
{
    S380 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S381
{
    public int x; public int y; public int z; public int w;

    public S381 scale(int s)
    {
        S381 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S381 step381(S381 a, S381 b)
{
    S381 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine381(c, b.scale(3)).scale(2);
}

S381 combine381(S381 a, S381 b)
{
    S381 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S382
{
    public int x; public int y; public int z; public int w;

    public S382 scale(int s)
    {
        S382 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S382 step382(S382 a, S382 b)
{
    S382 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine382(c, b.scale(3)).scale(2);
}

S382 combine382(S382 a, S382 b)
{
    S382 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S383
{
    public int x; public int y; public int z; public int w;

    public S383 scale(int s)
    {
        S383 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S383 step383(S383 a, S383 b)
{
    S383 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine383(c, b.scale(3)).scale(2);
}

S383 combine383(S383 a, S383 b)
{
    S383 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S384
{
    public int x; public int y; public int z; public int w;

    public S384 scale(int s)
    {
        S384 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S384 step384(S384 a, S384 b)
{
    S384 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine384(c, b.scale(3)).scale(2);
}

S384 combine384(S384 a, S384 b)
{
    S384 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S385
{
    public int x; public int y; public int z; public int w;

    public S385 scale(int s)
    {
        S385 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S385 step385(S385 a, S385 b)
{
    S385 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine385(c, b.scale(3)).scale(2);
}

S385 combine385(S385 a, S385 b)
{
    S385 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S386
{
    public int x; public int y; public int z; public int w;

    public S386 scale(int s)
    {
        S386 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S386 step386(S386 a, S386 b)
{
    S386 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine386(c, b.scale(3)).scale(2);
}

S386 combine386(S386 a, S386 b)
{
    S386 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S387
{
    public int x; public int y; public int z; public int w;

    public S387 scale(int s)
    {
        S387 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S387 step387(S387 a, S387 b)
{
    S387 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine387(c, b.scale(3)).scale(2);
}

S387 combine387(S387 a, S387 b)
{
    S387 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S388
{
    public int x; public int y; public int z; public int w;

    public S388 scale(int s)
    {
        S388 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S388 step388(S388 a, S388 b)
{
    S388 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine388(c, b.scale(3)).scale(2);
}

S388 combine388(S388 a, S388 b)
{
    S388 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S389
{
    public int x; public int y; public int z; public int w;

    public S389 scale(int s)
    {
        S389 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S389 step389(S389 a, S389 b)
{
    S389 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine389(c, b.scale(3)).scale(2);
}

S389 combine389(S389 a, S389 b)
{
    S389 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S390
{
    public int x; public int y; public int z; public int w;

    public S390 scale(int s)
    {
        S390 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S390 step390(S390 a, S390 b)
{
    S390 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine390(c, b.scale(3)).scale(2);
}

S390 combine390(S390 a, S390 b)
{
    S390 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S391
{
    public int x; public int y; public int z; public int w;

    public S391 scale(int s)
    {
        S391 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S391 step391(S391 a, S391 b)
{
    S391 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine391(c, b.scale(3)).scale(2);
}

S391 combine391(S391 a, S391 b)
{
    S391 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S392
{
    public int x; public int y; public int z; public int w;

    public S392 scale(int s)
    {
        S392 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S392 step392(S392 a, S392 b)
{
    S392 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine392(c, b.scale(3)).scale(2);
}

S392 combine392(S392 a, S392 b)
{
    S392 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S393
{
    public int x; public int y; public int z; public int w;

    public S393 scale(int s)
    {
        S393 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S393 step393(S393 a, S393 b)
{
    S393 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine393(c, b.scale(3)).scale(2);
}

S393 combine393(S393 a, S393 b)
{
    S393 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S394
{
    public int x; public int y; public int z; public int w;

    public S394 scale(int s)
    {
        S394 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S394 step394(S394 a, S394 b)
{
    S394 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine394(c, b.scale(3)).scale(2);
}

S394 combine394(S394 a, S394 b)
{
    S394 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S395
{
    public int x; public int y; public int z; public int w;

    public S395 scale(int s)
    {
        S395 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S395 step395(S395 a, S395 b)
{
    S395 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine395(c, b.scale(3)).scale(2);
}

S395 combine395(S395 a, S395 b)
{
    S395 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S396
{
    public int x; public int y; public int z; public int w;

    public S396 scale(int s)
    {
        S396 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S396 step396(S396 a, S396 b)
{
    S396 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine396(c, b.scale(3)).scale(2);
}

S396 combine396(S396 a, S396 b)
{
    S396 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S397
{
    public int x; public int y; public int z; public int w;

    public S397 scale(int s)
    {
        S397 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S397 step397(S397 a, S397 b)
{
    S397 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine397(c, b.scale(3)).scale(2);
}

S397 combine397(S397 a, S397 b)
{
    S397 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S398
{
    public int x; public int y; public int z; public int w;

    public S398 scale(int s)
    {
        S398 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S398 step398(S398 a, S398 b)
{
    S398 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine398(c, b.scale(3)).scale(2);
}

S398 combine398(S398 a, S398 b)
{
    S398 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

public struct S399
{
    public int x; public int y; public int z; public int w;

    public S399 scale(int s)
    {
        S399 r;
        r.x = x * s; r.y = y * s + s; r.z = z * s - x; r.w = w * s + z;
        return r;
    }
}

public S399 step399(S399 a, S399 b)
{
    S399 c;
    c.x = a.x + b.x;
    c.y = a.y + b.y * 2 - a.x;
    c.z = a.z * b.z + b.y;
    c.w = (a.x + a.y + a.z + b.w) * (b.x - b.z);
    return combine399(c, b.scale(3)).scale(2);
}

S399 combine399(S399 a, S399 b)
{
    S399 r;
    r.x = a.x * b.w - b.y; r.y = a.y * b.z + b.x;
    r.z = a.z * b.y - b.w; r.w = a.w + b.x * b.z - a.y;
    return r;
}

// CHECK: [nameHint("S0")]
// CHECK: [nameHint("step0")]
// CHECK: [nameHint("combine399")]
// CHECK-NOT: EmbeddedDownstreamIR
