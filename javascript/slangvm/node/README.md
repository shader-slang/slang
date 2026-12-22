# Native HGVM for Node.js and Electron

The addon loads a Slang source module into a Vulkan-backed HGVM in the current process.
It implements constructors, method calls, stored fields, and live references entirely in
C++ through Node-API. No generated Slang source or JavaScript runtime wrapper is needed.

## Using a module

```js
const { createVM } = require("./slangvm.node");
const vm = createVM();

try {
  const scene = vm.load("./widget.slang");
  const material = scene.Material(0.25);
  const metallic = scene.Material.metallic(material);

  material.metallic = 0.75;
  console.log(metallic.value); // 0.75
  console.log(scene.shade(material, 2)); // 1.5 from Vulkan
  scene.fade(material);
  console.log(metallic.value); // 0.375
} finally {
  vm.close();
}
```

The [complete slider example](../../../examples/slangvm/node/widget.cjs) uses
[this Slang module](../../../examples/slangvm/node/widget.slang). A widget only needs
a reference with a `value` property. It can read and write that property each time the
control changes. It can also pass the reference directly to a Slang function taking
that field's type. HGVM reads the current value once for that call.

## Exposing a type

```slang
export public class Material
{
    public float metallic;

    [host] export public __init(float initial) { metallic = initial; }
    [host] export public float shade(float light) { return metallic * light; }
}
```

- Export the type and its host constructors and methods. A library can contain just
  these exports. A top-level `[host]` function is directly callable on the module.
- `scene.Material(0.25)` invokes the actual constructor. Call instance methods as
  `material.shade(2)` and static methods as `scene.Material.method(...)`.
- Use `Object.keys(scene)`, `Object.keys(scene.Material)` and `Object.keys(material)`
  to discover exports, field projections, and members. Both the projection
  `scene.Material.metallic` and a reference returned by it expose `typeName`
  and `writable`. These let a widget choose a control before reading a value.
- Public stored fields follow Slang's visibility and write permissions. Computed
  properties and borrowed parameters are outside this binding. Expose a host method
  for operations that need Slang code, validation, or side effects.
- Set initial values for writable class fields inside `__init`. The binding exposes
  the actual HGVM storage. In this compiler, a class declaration such as
  `public const uint reserved = 24;` can still read as zero in both Slang and JS.
  An exported method returning the constant is an alternative for a fixed limit.
- Classes retain object identity. A saved reference keeps its receiver alive.
  Reading a struct field copies its value. To change a nested struct, edit the
  returned struct and assign it back to its parent. Non-exported aggregate values
  can be passed back to Slang as opaque handles.
- HGBC `bool` maps to a JavaScript boolean. `int`, `uint`, `half`, `float`, and
  `double` map to numbers. Integer inputs must be integral and in range. When multiple
  overloads match, the binding rejects the call before executing any of them.
- `float2`, `float3` and `float4` map to plain JavaScript arrays. Assign a complete
  vector, for example `mixer.tint = [1, 0.5, 0.25]`. The binding checks all components
  and the exact length before changing the field. Reads produce independent copies.
- Fixed-size fields containing `int`, `uint`, `float` or the float vectors above
  produce array snapshots. A `float2 samples[2]` field reads as two pairs, such as
  `[[420, 0.7], [560, 0.4]]`. To pass the original array to Slang, use the field
  reference. Assigning JavaScript arrays to fixed-size Slang arrays is unsupported.
- Access is synchronous on the VM's owning thread. Objects do not cross VM or
  worker boundaries. Closing the VM invalidates its functions, values and references.
- Use `vm.load(path, paths, "main")` to compile a single host entry point. This also
  works when other host helpers in the same module are generic. Omitting the entry
  point makes all host entry points callable.
- Pass ordered include directories as the optional second argument to `vm.load(path, paths)`.
  The addon adds the matching standard module directory beside the loaded Slang
  compiler after those paths, so `import slang.runtime;` needs no manual include path.
  The addon also exposes this directory as `standardModulePath` for other compiler sessions.
  Pass a synchronous line callback to `createVM(onPrint)` to receive Slang `print` output.
  Retain the VM wrapper until you call `vm.close()` so its print callback stays live.

## Reflecting a compiled module

When `moduleReflectionVersion === 1`, pass a synchronous observer as the fourth
argument to `vm.load`. It runs once after a successful load, while the VM is busy.
The usual return value still contains the callable exports.

```js
const scene = vm.load("./widget.slang", [], "shade", (info) => {
  console.log(info.sessionId, info.dependencies, info.loadedModules);
});
```

`dependencies` lists the source module's file dependencies, including transitive
imports. `loadedModules` lists the module names known to this compiler session.
The VM-local `sessionId` identifies the shared import cache. The source directory
and ordered search paths must match to share a session. Start a new VM after
changing a loaded source file.

When `entryReflectionVersion === 1`, the selected host function has a frozen
signature. The module's `Symbol.for("slangvm.entry")` property and the observer's
`info.entry` share this object. Both are `undefined` when no entry was selected.

```js
const entry = scene[Symbol.for("slangvm.entry")];
console.log(entry.name, entry.returnTypeName);
for (const parameter of entry.parameters) {
  console.log(parameter.name, parameter.typeName, parameter.attributes);
}
```

Parameters follow declaration order, including repeated uses of the same type.
A zero-argument entry has an empty `parameters` array. Binding the module to a
new memory scope reuses the signature. Selecting another function from the
same source produces a separate signature.

When `typeReflectionVersion === 1`, each exported class or struct also has a
frozen description. The same description is available with or without a load
observer, including for types unused by a selected entry point. Pass
`undefined` as the third argument to observe a constructor-only library or
load every concrete entry in a module with no generic host entries.

```js
const library = vm.load("./controls.slang", [], undefined, (info) => {
  console.log(Object.keys(info.types));
});
const description = library.Controls[Symbol.for("slangvm.type")];
for (const field of description.fields) {
  if (field.public && field.writable) console.log(field.name, field.typeName);
}
```

The module's `Symbol.for("slangvm.types")` property and `info.types` share
the same frozen map, keyed by export name. A description has `name`, `kind`
(`"class"` or `"struct"`), `attributes` and ordered instance `fields`. Each
field records its `name`, `typeName`, `public` and `writable` flags, and
`attributes`. A scalar or short vector may also have a constant `defaultValue`
from its declaration. A constructor can set a different initial value.
Nonpublic fields have no field projection. With `entryReflectionVersion === 1`,
reflected array fields also carry `elementTypeName` and, when the outer size is
known and finite, `elementCount`. A field declared as `float3 values[4]` has
`elementTypeName === "float3"` and `elementCount === 4`.

User attributes carry their `name` and ordered literal `args`. A slot whose
value cannot be reflected is `undefined`. When available, `parameters` names
the attribute's fields and `attributes` describes its own annotations to one
level. These snapshots are independent of the lifetime of the VM.
`scope.bind` reuses them with fresh callable wrappers. Keep metadata keyed by
the actual module or constructor because different modules can use the same
export name.

Native Node-API addons can include [slangvm-node-reflection.h](slangvm-node-reflection.h)
and call `Slang::HGVM::Node::getModuleReflection(env, info)` inside the callback.
This borrows the original Slang module from the same compilation. The native
`entryPoint` is null when the third argument to `vm.load` is `undefined`.
Use the same Slang library as the VM. Copy the data you need before
returning. The native view expires even if the observer throws, while JavaScript
can retain the frozen names and dependency paths. Reentering or closing the VM
inside the callback is rejected.

## Updating a running program

Pass an offscreen window to a long-running Slang entry point. Slang controls the
loop. Every call to `processWindowEvents(window)` pauses the interpreter and runs
the JavaScript event callback on the VM thread. The next Slang instruction sees
any field edits made there. This example uses the
[headless test module](../tests/node/window.slang).

```js
const vm = createVM(console.log);
try {
  const graph = vm.load("./window.slang");
  const mixer = graph.Mixer();
  const gain = graph.Mixer.gain(mixer);
  const window = vm.createWindow(640, 480, {
    onEvents() {
      if (mixer.frames === 2) return false;
      gain.value = mixer.frames === 0 ? 2 : 5;
      return true;
    },
    onPresent() {},
  });
  console.log(graph.main(window, mixer)); // 7 from two iterations of one call
} finally {
  vm.close();
}
```

- The event callback returns `true` to continue, `false` to close, or an array
  of `[kind, key, button, x, y, scrollX, scrollY]` events for `pollInputEvent`.
  Use the numeric values of `InputEventType`, excluding `none` and `windowResize`.
  The new window queues its initial size as a windowResize event before any input.
  The input queue retains the latest 4096 unconsumed events.
- The event callback may read fields and update scalars and float vectors.
  Replacing a managed object could invalidate references held by the paused
  Slang frame. Do that between calls. Nested calls, module loads, and VM close
  are rejected until the outer invocation returns. Print and presentation
  callbacks cannot access fields.
- This example polls events without creating a surface. Programs that render
  can present RGBA8 unorm and RGBA8 sRGB surfaces as described below.
- All callbacks run synchronously. A long-running Slang call keeps the owning
  thread inside HGVM. For a live UI, run the VM in a worker and synchronously
  drain a message port or read shared input in the event callback. Do not rely
  on an asynchronous message listener in that worker while Slang is running.

For trusted programs, pass `{ workingDirectory: process.cwd() }` as the second argument to
`createVM(onPrint, options)` to enable native runtime file access. Relative paths start
there. This is a working directory, not a sandbox. Omit it to leave file services disabled.

## Reusing a VM across runs

When `memoryScopeVersion === 1`, the host can keep a loaded module and give each
run its own revocable wrappers. The host owns the VM and the original module.
Keep both private. Only one scope can be active on a VM at a time.

```js
const cached = vm.load("./window.slang");
function run() {
  const scope = vm.createScope();
  try {
    const graph = scope.bind(cached);
    const mixer = graph.Mixer();
    const gain = graph.Mixer.gain(mixer);
    const window = vm.createWindow(640, 480, {
      onEvents: () =>
        scope.obtainMemoryLock(() => {
          if (mixer.frames === 2) return false;
          gain.value = mixer.frames === 0 ? 2 : 5;
          return true;
        }),
      onPresent() {},
    });
    scope.requireLock();
    return graph.main(window, mixer);
  } finally {
    scope.close();
  }
}
console.log(run(), run()); // 7 7
```

Use `scope.bind` on modules from the same VM. While the scope is active, use
its wrappers for constructors, methods and entry points. Windows created by
`vm.createWindow` during the run belong to the active scope. After all calls
return, `scope.close()` invalidates scoped functions, objects, references and
windows. A subsequent run can bind the original module again. Close the VM
only after closing the last scope.

Setup can read and initialize fields directly. Call `scope.requireLock()`
to require a memory lock for subsequent field access even while idle.
Inside `onEvents` a scoped field always requires a lock. This includes field
projection, direct member access, `.value` and implicit reads of reference
arguments. Read the value under the lock before passing it to a function.

`scope.obtainMemoryLock(fn)` calls `fn` synchronously on the VM thread when
idle or paused in `onEvents`. Finish reading or writing before returning.
Nested locks, invoking Slang, loading a module and closing the scope or VM
are forbidden inside the callback. A thrown exception releases the lock and
propagates to the caller. Writes already made persist. Promises and thenables
are rejected. The lock covers host fields and provides no GPU synchronization.

## Presenting window frames

The addon exposes `windowFrameVersion` (currently `1`) and
`supportsSharedTextures` (a boolean describing the build). For each presentation
the VM calls `onPresent(frame)` exactly once. Use `frame.readPixels()` inside
the callback to obtain a tightly packed RGBA8 Node.js `Buffer`. Each buffer is
an independent copy and remains valid after the callback. The VM reads pixels
from the GPU only on the first request for that frame.

The [rendering fixture](../tests/node/present.slang) takes a window, frame count
and zero-based resize index. Use `-1` to keep the initial dimensions.

```js
const program = vm.load("./present.slang", [], "main");
const window = vm.createWindow(640, 480, {
  onEvents: () => true,
  onPresent(frame) {
    const pixels = frame.readPixels();
    console.log(frame.sequence, pixels.length, pixels.subarray(0, 4));
  },
});
program.main(window, 6, -1);
```

The default target is a private Vulkan image. For a consumer that can import
shared GPU textures, request `shared: true`. The example below assumes that
`viewer.importTexture` returns a synchronous boolean and that a failed import
leaves no outstanding reads.

```js
const window = vm.createWindow(640, 480, {
  shared: true,
  onEvents: () => true,
  onPresent(frame) {
    if (frame.handle && viewer.importTexture(frame)) return true;
    viewer.showPixels(frame.width, frame.height, frame.readPixels());
    return false;
  },
  waitForRelease(generation, sequence) {
    return viewer.waitForRelease(generation, sequence);
  },
});
```

| Field                  | Meaning                                                                                             |
| ---------------------- | --------------------------------------------------------------------------------------------------- |
| `width`, `height`      | Image dimensions in pixels, between 1 and 4096 per side.                                            |
| `format`, `colorSpace` | `"rgba8"` and either `"srgb"` or `"unspecified"`, matching the Slang surface.                       |
| `generation`           | Identifier within this VM. Creating or resizing a surface starts a new generation.                  |
| `sequence`             | Frame number within the generation, starting at 1.                                                  |
| `vendor`, `device`     | DXGI adapter vendor and device IDs, only for shared frames.                                         |
| `handles`, `handle`    | For shared frames, three borrowed NT handles and the current handle, `handles[(sequence - 1) % 3]`. |

On Windows, builds with the Vulkan SDK can present through a virtual swapchain.
The addon imports three D3D11 allocations into Vulkan on the same adapter.
Each acquisition returns a render target backed by one of those images. Use
the target only between acquisition and presentation. Release all aliases before
resizing. Presentation transfers the image to the external consumer and waits
for its GPU fence before calling `onPresent`. This requires no additional image
copy or CPU readback.

Open or duplicate borrowed handles during the callback. For another process,
duplicate them into that process before using them there. Close only your own
duplicates. The addon retires its handles when the surface is resized, destroyed,
or switched to a private target.

- For a shared frame, return a synchronous boolean. A consumer that keeps
  reading after returning `true` must supply `waitForRelease`. Before writing
  frame 4 the addon calls `waitForRelease(generation, 1)`, then waits for frame
  2 before writing frame 5, and so on. Repeated `waitForSurface` calls reserve
  the same slot. Return `true` only when the specified frame is no longer in use.
  Omit this callback if the consumer finishes reading inside `onPresent`.
- Finish all external reads before calling `frame.readPixels()`. This reclaims
  the current image for Vulkan. Do not start another external read of that image.
  Returning `false` from `onPresent` disables sharing for subsequent acquisitions
  on that window. To recover a rejected frame, request its pixels before returning.
- If sharing is unavailable or `waitForRelease` returns `false`, the VM uses a
  private render target before Slang draws. A private frame has no handle and
  its callback may return `undefined` or a boolean. Returning a promise from
  either callback interrupts the invocation.

## Measuring GPU work

Use `createVM(onPrint, { track: true })` to collect optional HGVM pipeline timings. Call
`vm.takeStats()` for the interval since the last snapshot, including from the
presentation callback. The result reports dispatches, draws, blits, submits,
executions, timed executions, GPU milliseconds (`gpuMs`) and per-pipeline timings.
GPU completions may lag a frame. Builds without event tracking report zero counts.

## Building and testing

Use a native Slang build with slang-rhi and Vulkan support. The addon is opt-in.
Install the `node-api-headers` npm package under `javascript/slangvm` or pass its
package root as `SLANG_NODE_API_HEADERS`. On Unix, system Node development headers
also work. No Node library or npm package is required at runtime.

```sh
cmake -S . -B build -DSLANG_ENABLE_SLANGVM_NODE=ON -DSLANG_NODE_API_HEADERS=/path/to/node-api-headers
cmake --build build --config Release --target slangvm-node
ctest --test-dir build -C Release -R "slangvm-node-(fields|types|scopes)" --output-on-failure
```

The tests cover private targets, snapshot lifetimes, row padding and resizing.
Set `SLANG_NODE_REQUIRE_SHARED_TEXTURES=1` to require shared presentation and
exercise slot reuse and recovery on a compatible Windows GPU.

Linking also writes `slangvm.node.json` alongside the addon. It records the build
version and, when available, the Git commit and whether the checkout was modified.
Keep this metadata with the binary to identify the build without loading the addon.

Use the build's binary directory on Windows or module directory on Unix. Keep
the matching Slang compiler and runtime dependencies available to the loader.
For example, with the Windows `vs2022-dev` preset, run the following from the repository root.

```sh
node examples/slangvm/node/widget.cjs build/windows-vs2022-dev/Release/bin/slangvm.node
node --expose-gc javascript/slangvm/tests/node/fields.cjs build/windows-vs2022-dev/Release/bin/slangvm.node
node --expose-gc javascript/slangvm/tests/node/types.cjs build/windows-vs2022-dev/Release/bin/slangvm.node
node --expose-gc javascript/slangvm/tests/node/scopes.cjs build/windows-vs2022-dev/Release/bin/slangvm.node
```
