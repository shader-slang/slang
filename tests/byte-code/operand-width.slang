//TEST:INTERPRET(filecheck=CHECK):

// The VM reads the count of a shift as the type of the shifted value, and an element index
// as a 32-bit integer. The emitter has to convert an operand of another width first, or the
// VM reads the wrong bytes: the high-order half of a wider operand on a big-endian host, and
// whatever follows a narrower operand on any host.
//
// The helpers keep the values out of reach of constant folding.

// An element index that is narrower than the 32 bits the VM reads, in a struct that keeps
// the bytes after it from being 0.
struct Narrow
{
    uint8_t index;
    // The bytes that follow `index` are not 0.
    uint8_t pad0;
    uint16_t pad1;
}

// Returns a `Narrow` with index 2 and all bits set in the bytes that follow it.
Narrow getNarrow()
{
    Narrow n;
    n.index = uint8_t(2);
    n.pad0 = uint8_t(0xFF);
    n.pad1 = uint16_t(0xFFFF);
    return n;
}

int id32(int x)
{
    return x;
}
int64_t id64(int64_t x)
{
    return x;
}
uint8_t id8(uint8_t x)
{
    return x;
}

// Indexes, stores and shifts with operands that are wider or narrower than the VM reads.
void main()
{
    int values[4] = { id32(10), id32(20), id32(30), id32(40) };
    let narrow = getNarrow();
    int64_t wide = id64(3);

    //CHECK: index 30 40
    printf("index %d %d\n", values[narrow.index], values[wide]);

    values[narrow.index] = id32(-1);
    values[wide] += id32(2);
    //CHECK: store -1 42
    printf("store %d %d\n", values[2], values[3]);

    //CHECK: shift 8589934592 2 16
    printf(
        "shift %lld %lld %d\n",
        id64(1) << id32(33),
        id64(0x400000000LL) >> id8(uint8_t(33)),
        id32(1) << id64(4));

    let v = vector<int64_t, 2>(id64(1), id64(3)) << vector<int, 2>(id32(40), id32(1));
    //CHECK: vector 1099511627776 6
    printf("vector %lld %lld\n", v.x, v.y);
}
