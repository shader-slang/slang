// Scalar 8- and 16-bit stores into a byte-address buffer whose words already hold data, and
// signed 8- and 16-bit loads, on Metal and on the CPU.
//
// Each store writes part of a word that starts as 0xDEADBEEF, and the test reads the whole word
// back, so a store that writes more than its own bytes changes a neighbouring byte. The signed
// loads check that the value is sign-extended. byte-address-buffer-sub-word.slang covers the
// unsigned loads and neighbouring invocations storing the two halves of one word.

//TEST:SIMPLE(filecheck=MTL): -target metal -stage compute -entry computeMain
//TEST:COMPARE_COMPUTE(targets=metal, filecheck-buffer=CHECK):-output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// Each store writes only its own bytes, never the whole word.
// MTL-NOT: >>2] = as_type<uint32_t>({{\(|ushort\(|uchar\(|char\(|half\(|[0-9.]+h\)}}
// MTL: ((device ushort*)(
// MTL-NOT: >>2] = as_type<uint32_t>({{\(|ushort\(|uchar\(|char\(|half\(|[0-9.]+h\)}}
// MTL: ((device uchar*)(
// MTL-NOT: >>2] = as_type<uint32_t>({{\(|ushort\(|uchar\(|char\(|half\(|[0-9.]+h\)}}

// Word 1 holds int16_t 32767 (bytes 4-5) and -32767 (bytes 6-7).
//TEST_INPUT:ubuffer(data=[0 2147581951], stride=4):name=src
ByteAddressBuffer src;

//TEST_INPUT:ubuffer(data=[3735928559 3735928559 3735928559 3735928559], stride=4):name=tmp
RWByteAddressBuffer tmp;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0], stride=4):out,name=output
RWStructuredBuffer<uint> output;

// CHECK: type: uint32_t
// int16_t 32767 and -32767
// CHECK-NEXT: 32767
// CHECK-NEXT: 4294934529
// Words after Store<half>(2, 3.0), Store<uint8_t>(5, 0x55), Store<uint16_t>(8, 0x1234),
// and Store<int8_t>(15, -2): 0x4200BEEF, 0xDEAD55EF, 0xDEAD1234, 0xFEADBEEF
// CHECK-NEXT: 1107345135
// CHECK-NEXT: 3735901679
// CHECK-NEXT: 3735884340
// CHECK-NEXT: 4272799471
// int8_t -2 read back from byte offset 15
// CHECK-NEXT: 4294967294

[numthreads(1, 1, 1)]
void computeMain()
{
    output[0] = uint(int(src.Load<int16_t>(4)));
    output[1] = uint(int(src.Load<int16_t>(6)));

    tmp.Store<half>(2, half(3.0));
    tmp.Store<uint8_t>(5, uint8_t(0x55));
    tmp.Store<uint16_t>(8, uint16_t(0x1234));
    tmp.Store<int8_t>(15, int8_t(-2));
    output[2] = tmp.Load<uint>(0);
    output[3] = tmp.Load<uint>(4);
    output[4] = tmp.Load<uint>(8);
    output[5] = tmp.Load<uint>(12);
    output[6] = uint(int(tmp.Load<int8_t>(15)));
}
