# Host functions

`[host]` marks code that the VM executes on the CPU. Unlike device code, host code can allocate resources,
dispatch GPU work, and use host-specific APIs like window creation & input handling.

<!-- runnable: host-answer -->

```slang
import slang.runtime;

// A host function can launch GPU work and return its result.
[host]
public uint answer()
{
    let values = RWStructuredBuffer<uint>::alloc(4);
    Grid(4).dispatch((uint i) => { values[i] = 40 + i; });

    // Waits for the dispatch, then reads back one element.
    return values[2];
}

[host]
void main()
{
    print(answer()); // 42
}
```

`answer` runs on the host; the lambda runs on the GPU. Host indexing waits for the result.
Call concrete host exports from [Python, C++, or JavaScript](interoperability.md).

## Allocate buffers and textures

Allocate resources inside a host function:

<!-- runnable: allocate-resources -->

```slang
import slang.runtime;

[host]
void main()
{
    // GPU memory; nothing is copied from the CPU.
    let values = RWStructuredBuffer<float>::alloc(1024);
    let image = RWTexture2D<float4>::alloc(640, 480);
    print("Allocated one buffer and one texture.");
}
```

Allocation reserves storage; initialize contents before reading. See
[resource indexing and transfers](resources.md#resource-indexing-and-transfers) for
single-element access, range views, uploads, readbacks, and buffer-to-buffer copies.

## Surface waits and input timing

For an interactive native window, call `waitForSurface(surface)` before pumping the next frame's
input with `processWindowEvents(window)` and `pollInputEvent(window)`. The wait reserves an
available presentation image internally. Input handling and offscreen rendering can then submit
GPU work, including picking and readbacks. Call `tryAcquireSurfaceTexture` only when that work
is finished, immediately before the final blit and `tryPresentSurface`.

`waitForSurface` returns `false` if the drawable area is unavailable or the swapchain needs an
explicit `resizeSurface`. Repeated waits reuse the reservation, and resizing or releasing the
surface discards it. Acquisition also works without a preceding wait. This is an image
availability wait; it does not promise a particular display time or presentation queue depth.

Use `surface.getDimensions()` to size the initial offscreen target without acquiring an image.
It returns the configured image dimensions, or zero dimensions for an unconfigured surface.
Keep acquired textures local to a drawing helper so their references are released before resize.

In the browser, `processWindowEvents` already yields to the browser's frame scheduler.
`waitForSurface` checks readiness there; canvas acquisition stays inside final presentation so
a suspended computation cannot retain an expired canvas texture.

???+ note "Behind the scenes"

    **Reference counting.** Resource values retain their allocations. Copies and closures keep
    them alive, and queued GPU commands retain what they use until completion. You can return a
    buffer from a helper without managing a separate owner object.

    **Automatic barriers.** The VM tracks resource use and inserts the transitions and ordering
    needed between uploads, dispatches, draws, and readbacks. This does not resolve races between
    threads inside a shader.

    **Allocation pooling.** The `h-slang` VM maintains a pool of allocated buffers. Released buffers aren't freed immediately unless evicted due to memory requirements (or VM tear-down), and are instead cached against the descriptor (size, stride, format, access flags). A subsequent allocation with an exact matching descriptor can reuse a cached buffer, avoiding a fresh native allocation.

    This leverages the fact the majority of subsequent allocation requests of the next frame/iteration usually have the same descriptor.

    A follow-up task is to implement more sophisticated pooling: if an exact match isn't available, use a closest match (e.g. closest larger buffer)

    See [resource types and limitations](resources.md) and the
    [buffer pool implementation](../../source/slang-hgvm/slang-hgvm-buffer-pool.h).

## Host and device arithmetic

Host code follows the same arithmetic rules as HLSL device code, so a helper called from both
sides gives the same answer:

- A shift amount is masked to the value's bit width: `x << 32` is `x` and `x << 33` is `x << 1`.
  `>>` is arithmetic for signed values and logical for unsigned values.
- A float-to-integer conversion truncates toward zero, saturates to the destination range, and
  converts NaN to zero: `int(3e9)` is `2147483647` and `uint(-1.5)` is `0`.
- `asuint`, `asint`, and `asfloat` keep every bit, and `abs(-0.0)` is `+0.0`.
- `round` sends a halfway value to its even neighbor: `round(2.5)` is `2.0` and `round(3.5)` is
  `4.0`.
- `rint` rounds the same way as `round`.
- `fmod(x, y)` is `x - y * trunc(x / y)`, so the result has the sign of `x`.
- `min`, `max`, `fmin`, `fmax`, and their three-operand forms such as `min3` and `median3` skip
  a NaN operand and return the other one.
- `copysign(x, y)` takes the sign bit of `y`, so a negative zero and a negative NaN both make the
  result negative.
- `firstbithigh` and `firstbitlow` return `0xffffffff` when there is no bit to report.
  `firstbithigh` of a negative value reports its highest zero bit.
- `select`, and `?:`, `&&`, and `||` on vectors, evaluate every operand and choose lane by lane.
  A chosen value is copied unchanged, including a NaN payload and the sign of a zero.

Host code has no 8-bit, 16-bit, or 64-bit integers, so a library function that needs one is
rejected when it is compiled for the host. For example, `nextafter` accepts `float` operands
only, and `packUnorm4x8` works where the overloads of `packUint4x8` that take 16-bit integers do
not.

GPU backends add a few differences of their own:

- **CUDA shifts.** Slang's CUDA output does not mask shift amounts, so on CUDA a shift by 32 or
  more returns `0` instead of matching host code. Keep shift amounts below the bit width in code
  that must agree on every backend.
- **Subnormals.** D3D12 and most Vulkan drivers flush subnormal floats to zero; host code keeps
  them.
- **NaN payloads.** GPU arithmetic may return a different NaN bit pattern than host code; both
  are NaN.
- **Half round trips.** The NVIDIA Vulkan driver can drop a `float(half(x))` round trip, so an
  out-of-range value stays finite on the GPU while host code rounds it to infinity.
- **Approximate math.** Device `rsqrt`, `rcp`, `normalize`, and similar functions may differ from
  host code by a few units in the last place.
- **`select` on a comparison.** When `a` or `b` is NaN, the result of `select(a < b, a, b)` is
  implementation-dependent on GPUs: a compiler may treat it as `min(a, b)` and return the operand
  that is not NaN. Host code always returns `b`.
- **Non-finite products.** The NVIDIA Vulkan driver can return infinity for a matrix product
  whose terms include `0 * inf`, where host code and D3D12 return NaN.
- **Packing a NaN.** SPIR-V leaves `packSnorm4x8` and `packSnorm2x16` of a NaN undefined. The
  NVIDIA Vulkan driver packs the largest positive value, where host code and D3D12 pack the
  largest negative value.
- **`D3DCOLORtoUBYTE4` outside [0, 1].** HLSL scales by 255.001953, and host code and the other
  backends scale by 255.001999, so the results agree for colors and can differ in the low bits
  for much larger values.
