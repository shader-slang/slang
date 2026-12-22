"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const native = require(path.resolve(process.argv[2]));
const { createVM } = native;
assert.equal(native.windowFrameVersion, 1);
assert.equal(native.moduleReflectionVersion, 1);
assert.equal(typeof native.supportsSharedTextures, "boolean");
const widgetPath = path.resolve(__dirname, "../../../../examples/slangvm/node/widget.slang");

function checkWidget(scene) {
    const material = scene.Material(0.25);
    assert(material instanceof scene.Material);
    assert.equal(scene.Material.metallic.typeName, "float");
    assert.equal(scene.Material.metallic.writable, true);
    const field = scene.Material.metallic(material);
    assert.equal(field.typeName, "float");
    assert.equal(field.writable, true);
    assert.equal(field.value, 0.25);

    material.metallic = 0.75;
    assert.equal(field.value, 0.75);
    assert.equal(scene.shade(material, 2), 1.5);
    field.value = 0.5;
    scene.fade(material);
    assert.equal(material.metallic, 0.25);
    assert.equal(field.value, 0.25);
    assert.equal(scene.shade(material, field), 0.0625);

    assert.throws(() => scene.Material.metallic({}));
    assert.throws(() => scene.fade({ metallic: 1 }));
    assert.throws(() => Reflect.get(material, "metallic", {}));
    assert.throws(() => { field.value = "invalid"; });
    assert.equal(material.metallic, 0.25);
}

function checkScalars({ Controls }) {
    const c = Controls(3, false);
    assert.equal(Controls(3).offset, 4);
    assert.equal(c.offset, 5);
    assert.equal(c.shifted(3), 8);
    const detached = Controls(5).shifted;
    global.gc?.();
    assert.equal(detached(1), 7);
    assert.equal(Controls.twice(3), 6);
    assert.equal(c.enabled, false);
    assert.throws(() => Controls());
    assert.throws(() => Controls(1, true, 3));
    assert.throws(() => Controls(0.5));

    c.enabled = true;
    c.offset = -2147483648;
    c.samples = 4294967295;
    c.scale = Math.PI;
    c.opacity = 0.5;
    assert.equal(c.opacity, 0.5);
    assert.equal(c.enabled, true);
    assert.equal(c.offset, -2147483648);
    assert.equal(c.samples, 4294967295);
    assert.equal(c.scale, Math.PI);
    assert.throws(() => { c.enabled = 1; });
    assert.throws(() => { c.offset = 2147483648; });
    assert.throws(() => { c.samples = -1; });

    for (const name of ["seed", "revision"]) {
        assert.equal(name in c, false);
        assert.equal(name in Controls, false);
    }
    const reserved = Controls.reserved(c);
    assert.equal(reserved.writable, false);
    assert.equal(Controls.reserved.typeName, "uint");
    assert.equal(reserved.value, 0);
    assert.throws(() => { c.reserved = 5; });
    assert.throws(() => { reserved.value = 5; });
    assert.equal(c.reserved, 0);
}

function checkOwnership({ Controls, Panel }) {
    assert.equal(Panel(10).controls.offset, 11);
    const panel = Panel(Controls(2));
    const slot = Panel.controls(panel);
    const original = slot.value;
    assert(original instanceof Controls);
    assert(!(original instanceof Panel));
    panel.controls.offset = 42;
    assert.equal(original.offset, 42);

    slot.value = Controls(6);
    panel.controls = panel.controls;
    global.gc?.();
    assert.equal(original.offset, 42);
    assert.equal(slot.value.offset, 7);
    assert.equal(Panel(slot).controls.offset, 7);
    assert.throws(() => { panel.controls = panel; });
    assert.throws(() => Controls.offset(panel));
    const getter = Object.getOwnPropertyDescriptor(original, "offset").get;
    assert.throws(() => getter.call(panel));
    assert.equal(getter.call(slot.value), 7);
    assert.equal(panel.controls.offset, 7);
}

function checkModuleIdentity(vm) {
    const alpha = vm.load(path.join(__dirname, "identity_alpha.slang"));
    const beta = vm.load(path.join(__dirname, "identity_beta.slang"));
    const consumer = vm.load(path.join(__dirname, "identity_consumer.slang"));

    // Both programs export Sample. Each constructor and field belongs to its own definition.
    const a = alpha.Sample(3);
    const b = beta.Sample(4, 5);
    assert.equal(alpha.readSample(a), 3);
    assert.equal(beta.readSample(b), 20);
    assert.throws(() => alpha.readSample(b));
    assert.throws(() => beta.readSample(a));
    assert.throws(() => beta.Sample.value(a));
    assert.throws(() => alpha.Sample.value(b));

    // Equal layouts still describe distinct declarations. An import of alpha is the same type.
    const tag = alpha.Tag(7);
    assert.equal(alpha.readTag(tag), 7);
    assert.equal(beta.readTag(beta.Tag(8)), 8);
    assert.throws(() => beta.readTag(tag));
    assert.throws(() => beta.Tag.id(tag));
    alpha.Sample.value(a).value = 6;
    assert.equal(consumer.readImported(a), 6);
    assert.throws(() => consumer.readImported(b));
}

function checkForeignVM(scene) {
    const foreign = createVM();
    try {
        const other = foreign.load(widgetPath);
        const m = other.Material(0.5);
        assert(!(m instanceof scene.Material));
        assert.throws(() => scene.fade(m));
        assert.throws(() => scene.Material.metallic(m));
        assert.throws(() => scene.Material(other.Material.metallic(m)));
        assert.equal(m.metallic, 0.5);
    } finally {
        foreign.close();
    }
}

function checkWindow() {
    const file = path.join(__dirname, "window.slang");
    const lines = [];
    let gain, program, window, mixer;
    const vm = createVM(line => {
        lines.push(line);
        // Printing is outside the event hook.
        assert.throws(() => { gain.value = 100; });
    }, { track: true });

    try {
        program = vm.load(file, [__dirname]);
        mixer = program.Mixer();
        gain = program.Mixer.gain(mixer);
        const tint = program.Mixer.tint(mixer);
        assert.equal(tint.typeName, "float3");
        assert.equal(program.Mixer.origin.typeName, "float2");
        assert.equal(program.Mixer.weights.typeName, "float4");
        assert.deepEqual(tint.value, [1, 1, 1]);
        const copy = tint.value;
        copy[0] = 99;
        assert.deepEqual(tint.value, [1, 1, 1]);
        mixer.origin = [0.25, 0.5];
        mixer.weights = [1, 2, 3, 4];
        assert.deepEqual(mixer.weights, [1, 2, 3, 4]);
        for (const invalid of [[1], [1, 2], [1, 2, 3, 4], [1, 2, "3"], [1, 2, NaN]])
            assert.throws(() => { tint.value = invalid; });
        assert.throws(() => { gain.value = [1, 2]; });
        assert.throws(() => { mixer.gains = [1, 2]; });
        assert.deepEqual(mixer.tint, [1, 1, 1]);
        let calls = 0;
        window = vm.createWindow(32, 32, () => {
            assert.equal(mixer.frames, calls);
            const stats = vm.takeStats();
            assert.deepEqual(stats.pipelines, []);
            for (const name of ["dispatches", "draws", "blits", "timed", "executions", "submits", "gpuMs"])
                assert.equal(stats[name], 0);
            assert.throws(() => program.main(window, mixer));
            assert.throws(() => vm.load(file));
            assert.throws(() => vm.close());
            ++calls;
            if (calls === 1) {
                gain.value = 2;
                tint.value = [1, 2, 3];
                return [[5, 0, 3, 10, 20, 0, 0]];
            }
            if (calls === 2) {
                assert.equal(gain.value, 2);
                mixer.gain = 5;
                assert.deepEqual(mixer.tint, [1, 2, 3]);
                mixer.tint = [4, 5, 6];
                return true;
            }
            return false;
        }, () => assert.fail("No surface was created"));
        global.gc?.();
        assert.equal(program.main(window, mixer), 17);
        assert.equal(calls, 3);
        assert.equal(gain.value, 5);
        assert.equal(mixer.frames, 2);
        assert.deepEqual(mixer.samples, [[1.25, 2.5], [4.25, 5.5]]);
        assert.deepEqual(mixer.offsets, [0, -1]);
        assert.deepEqual(mixer.indices, [1, 2]);
        assert.deepEqual(program.Mixer.gains(mixer).value, [2, 5]);
        assert.deepEqual(mixer.scaled([2, 3, 4]), [10, 15, 20]);
        assert.deepEqual(mixer.scaled(tint), [20, 25, 30]);
        assert.deepEqual(lines, ["tick", "tick"]);

        const failure = new Error("Window callback stopped");
        const broken = vm.createWindow(32, 32, () => { throw failure; }, () => {});
        assert.throws(() => program.main(broken, mixer), e => e === failure);
        // An exception unwinds the active invocation and restores ordinary field access.
        gain.value = 7;
        assert.equal(mixer.gain, 7);
        const invalid = vm.createWindow(32, 32, () => [[5, 0]], () => {});
        assert.throws(() => program.main(invalid, mixer));
        const closed = vm.createWindow(32, 32, () => false, () => {});
        assert.equal(program.main(closed, mixer), 0);
        assert.throws(() => vm.createWindow(0, 32, () => true, () => {}));
    } finally {
        vm.close();
    }
    assert.throws(() => program.main(window, mixer));
    assert.throws(() => gain.value);
    assert.throws(() => vm.takeStats());
}

function checkPresentation(vm) {
    const callbacks = { onEvents: () => true, onPresent: () => true };
    for (const invalid of [
        { shared: 1 }, { shared: "yes" }, { onEvents: null },
        { onPresent: false }, { waitForRelease: {} },
    ]) {
        assert.throws(() => vm.createWindow(32, 16, { ...callbacks, ...invalid }));
    }

    const program = vm.load(path.join(__dirname, "present.slang"), [], "main");
    const baseline = [];
    let previous;
    const offscreen = vm.createWindow(32, 16, {
        ...callbacks,
        onPresent(frame) {
            assert.equal(frame.handle, undefined);
            assert.equal(frame.format, "rgba8");
            assert.equal(frame.colorSpace, "unspecified");
            assert.equal(frame.sequence, baseline.length + 1);
            const pixels = frame.readPixels();
            assert(Buffer.isBuffer(pixels));
            assert.equal(pixels.length, 32 * 16 * 4);
            if (previous) {
                assert.equal(frame.generation, previous.generation);
                assert.throws(() => previous.readPixels(), /only valid during onPresent/);
            } else {
                // The buffer belongs to JS and the snapshot is independent of mutations.
                const copy = frame.readPixels();
                assert.deepEqual(pixels, copy);
                copy.fill(0);
                assert.deepEqual(frame.readPixels(), pixels);
                assert.throws(() => frame.readPixels.call(vm), /Invalid HGVM receiver/);
            }
            baseline.push(pixels);
            previous = frame;
        },
    });
    program.main(offscreen, 6, -1);
    assert.equal(baseline.length, 6);
    assert(!baseline[0].equals(baseline[1]));
    assert.throws(() => previous.readPixels(), /only valid during onPresent/);

    // No row padding escapes through the JS buffer, including after a resize.
    const odd = vm.createWindow(17, 13, {
        ...callbacks,
        shared: false,
        onPresent(frame) {
            const pixels = frame.readPixels();
            assert.equal(pixels.length, frame.width * frame.height * 4);
            assert.deepEqual(pixels, Buffer.alloc(pixels.length, baseline[oddCount].subarray(0, 4)));
            assert.equal(frame.width, oddCount === 0 ? 17 : 34);
            assert.equal(frame.height, 13);
            ++oddCount;
        },
    });
    let oddCount = 0;
    program.main(odd, 3, 1);
    assert.equal(oddCount, 3);

    // An exception also invalidates the borrowed image, without closing the VM.
    const error = new Error("Presentation failed");
    const failed = vm.createWindow(32, 16, {
        ...callbacks,
        onPresent(frame) {
            previous = frame;
            throw error;
        },
    });
    assert.throws(() => program.main(failed, 1, -1), e => e === error);
    assert.throws(() => previous.readPixels(), /only valid during onPresent/);

    // A one-shot renderer gets one opportunity to read its exact image.
    const shared = { ...callbacks, shared: true };
    const offers = [];
    const rejected = vm.createWindow(32, 16, {
        ...shared,
        onPresent(frame) {
            offers.push(frame);
            assert.deepEqual(frame.readPixels(), baseline[0]);
            return false;
        },
    });
    program.main(rejected, 1, -1);
    assert.equal(offers.length, 1);
    assert.equal(offers[0].sequence, 1);
    assert.throws(() => offers[0].readPixels(), /only valid during onPresent/);
    if (!offers[0].handle) {
        assert.notEqual(process.env.SLANG_NODE_REQUIRE_SHARED_TEXTURES, "1",
            "Expected a shared texture but the device or build used a private target");
        return;
    }
    assert.equal(native.supportsSharedTextures, true);

    // Allow one slot to be reused, then reject the second reuse. The current
    // and all subsequent presents must be private, without further release waits.
    let generation, handles;
    const events = [];
    const window = vm.createWindow(32, 16, {
        ...shared,
        onPresent(frame) {
            if (!frame.handle) {
                events.push(frame.readPixels());
                return;
            }
            generation ??= frame.generation;
            handles ??= frame.handles;
            assert(generation > offers[0].generation);
            assert.equal(frame.generation, generation);
            assert.equal(frame.width, 32);
            assert.equal(frame.height, 16);
            assert(Number.isInteger(frame.vendor) && Number.isInteger(frame.device));
            assert.equal(handles.length, 3);
            assert.equal(new Set(handles).size, 3);
            assert(handles.every(h => Number.isInteger(h) && h > 0));
            assert.deepEqual(frame.handles, handles);
            assert.equal(frame.handle, handles[(frame.sequence - 1) % handles.length]);
            events.push(frame.sequence);
            return true;
        },
        waitForRelease(id, sequence) {
            assert.equal(id, generation);
            events.push("release " + sequence);
            return sequence === 1;
        },
    });
    program.main(window, 6, -1);
    assert.deepEqual(events, [1, 2, 3, "release 1", 4, "release 2", baseline[4], baseline[5]]);

    // Each resize starts a fresh pool. Repeated waitForSurface and acquire
    // together must request just one consumer release for each recycled slot.
    const sizes = [], released = [];
    const resizing = vm.createWindow(32, 16, {
        ...shared,
        onPresent(frame) {
            assert(frame.handle);
            sizes.push([frame.generation, frame.sequence, frame.width]);
            return true;
        },
        waitForRelease(id, sequence) {
            released.push([id, sequence]);
            return true;
        },
    });
    program.main(resizing, 8, 4);
    assert.equal(sizes.length, 8);
    const first = sizes[0][0], second = sizes[4][0];
    assert(first > generation && second > first);
    assert.deepEqual(sizes, [1, 2, 3, 4].map(i => [first, i, 32])
        .concat([1, 2, 3, 4].map(i => [second, i, 64])));
    assert.deepEqual(released, [[first, 1], [second, 1]]);

    // The failed offer can be a recycled image. Verify exact pixels on
    // readback and keep the remaining frames on a private target.
    const recovered = [];
    const lateFailure = vm.createWindow(32, 16, {
        ...shared,
        onPresent(frame) {
            assert.equal(Boolean(frame.handle), frame.sequence <= 4);
            if (frame.sequence < 4) return true;
            recovered.push(frame.readPixels());
            return false;
        },
    });
    program.main(lateFailure, 6, -1);
    assert.deepEqual(recovered, baseline.slice(3));

    const invalid = vm.createWindow(32, 16, { ...shared, onPresent: () => undefined });
    assert.throws(() => program.main(invalid, 1, -1), /return a boolean synchronously/);
}

checkWindow();

const lines = [];
const vm = createVM(line => lines.push(line));
let scene, saved;
try {
    let snapshot;
    assert.throws(() => vm.load(widgetPath, [], "shade", {}), /synchronous callback/);
    const selected = vm.load(widgetPath, [], "shade", info => {
        assert.equal(snapshot, undefined);
        snapshot = info;
        assert.ok(Number.isInteger(info.sessionId) && info.sessionId > 0);
        assert.ok(info.dependencies.some(file => path.basename(file) === "widget.slang"));
        assert.ok(info.loadedModules.includes("widget"));
        assert.ok(Object.isFrozen(info) && Object.isFrozen(info.dependencies));
        assert.throws(() => vm.close(), /active/);
        assert.throws(() => vm.load(widgetPath), /reentrant/);
    });
    global.gc?.();
    assert.ok(snapshot.dependencies.length);
    const failure = Error("observer failed");
    assert.throws(() => vm.load(widgetPath, [], "shade", () => { throw failure; }),
        error => error === failure);
    assert.throws(() => vm.load(widgetPath, [], "shade", async () => {}), /synchronous/);
    vm.load(widgetPath, [], "shade", info => assert.equal(info.sessionId, snapshot.sessionId));
    vm.load(widgetPath, [__dirname], "shade", info => assert.notEqual(info.sessionId, snapshot.sessionId));
    assert.equal(typeof selected.shade, "function");
    assert.throws(() => vm.load(widgetPath, [], "missingEntry"));
    scene = vm.load(widgetPath);
    checkWidget(scene);
    const library = vm.load(path.join(__dirname, "controls.slang"));
    checkScalars(library);
    checkOwnership(library);
    checkForeignVM(scene);
    checkModuleIdentity(vm);
    checkPresentation(vm);
    assert(lines.includes("resized"));

    // The reference alone keeps its receiver alive.
    saved = scene.Material.metallic(scene.Material(0.5));
    global.gc?.();
    assert.equal(saved.value, 0.5);
} finally {
    vm.close();
}

vm.close();
assert.throws(() => vm.load(widgetPath));
assert.throws(() => saved.value);
assert.throws(() => { saved.value = 0.75; });
assert.throws(() => scene.Material(0.25));
console.log("HGVM native Node field and Vulkan tests passed.");
