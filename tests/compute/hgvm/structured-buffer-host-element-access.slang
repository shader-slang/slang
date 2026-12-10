//TEST:INTERPRET(hgvm): -api default

// Host code accesses a structured-buffer element through its element address. HGBC lowers a
// field store, an `inout` argument, and a read-modify-write into a readback of the element, the
// access on a local copy, and an upload of the element after the access.

import slang.runtime.core.simple_assert;

struct Payload
{
    float3 position;
    uint tag;
}

void bump(inout uint value)
{
    value += 3u;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void modify(RWStructuredBuffer<Payload> data)
{
    data[0].tag *= 2u;
}

[host]
void main()
{
    let data = RWStructuredBuffer<Payload>::alloc(2);
    data[0] = Payload(float3(1.0f, 2.0f, 3.0f), 1u);
    data[1] = Payload(float3(4.0f, 5.0f, 6.0f), 2u);

    data[0].tag = 5u;
    data[0].position.y = 7.0f;
    bump(data[1].tag);
    data[1].position *= 2.0f;
    assert(data[0].tag == 5u && !any(data[0].position != float3(1.0f, 7.0f, 3.0f)));
    assert(data[1].tag == 5u && !any(data[1].position != float3(8.0f, 10.0f, 12.0f)));

    // Each access transfers at its own program point, so it observes the dispatch before it.
    let before = data[0].tag;
    dispatch(modify, uint3(1, 1, 1))(data);
    let after = data[0].tag;
    assert(before == 5u && after == 10u);
}
