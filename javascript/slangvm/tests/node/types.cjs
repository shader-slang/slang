// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const native = require(path.resolve(process.argv[2]));
assert.equal(native.typeReflectionVersion, 1);
assert.equal(native.entryReflectionVersion, 1);

const entryKey = Symbol.for("slangvm.entry");

const typeKey = Symbol.for("slangvm.type");
const typesKey = Symbol.for("slangvm.types");
const file = name => path.join(__dirname, name + ".slang");

function checkFrozen(value) {
    if (!value || typeof value !== "object") return;
    assert.ok(Object.isFrozen(value));
    for (const child of Object.values(value)) checkFrozen(child);
}

function checkTypes(vm) {
    // The selected entry only takes an int. The module also has a generic
    // helper that cannot be a standalone entry point.
    let snapshot;
    const module = vm.load(file("reflection_types"), [__dirname], "identity", info => {
        checkFrozen(info.types);
        snapshot = info.types;
    });
    assert.equal(module.identity(12), 12);
    assert.deepEqual(module[entryKey], {
        name: "identity", returnTypeName: "int",
        parameters: [{ name: "x", typeName: "int", attributes: [] }],
    });
    assert.equal(module[typesKey], snapshot);
    assert.equal(module.Spectrum[typeKey], snapshot.Spectrum);
    assert.deepEqual(Object.keys(module.Spectrum), ["pitch", "tint", "samples", "enabled", "version"]);
    assert.equal(snapshot.Spectrum.name, "Spectrum");
    assert.equal(snapshot.Spectrum.kind, "class");
    assert.equal(snapshot.Geometry.kind, "struct");
    assert.equal(snapshot.Geometry.fields[0].defaultValue, 2);
    const { fields } = snapshot.Spectrum;
    assert.equal(module.Spectrum().pitch, 25);
    assert.deepEqual(fields[0], {
        name: "pitch", typeName: "float", public: true, writable: true, defaultValue: 12.5,
        attributes: [
            {
                name: "Frequency",
                args: [0, 100, 3, "pitch"],
                parameters: ["lower", "upper", "count", "title"],
                attributes: [{ name: "Origin", args: ["Hz"] }],
            },
            { name: "Unit", args: ["Hz"], parameters: ["name"], attributes: [] },
        ],
    });
    assert.equal(fields[1].typeName, "float3");
    assert.deepEqual(fields[1].defaultValue, [0.25, 0.5, 1]);
    assert.equal(fields[2].defaultValue, 8);
    assert.equal(fields[3].defaultValue, true);
    assert.deepEqual(fields[4], {
        name: "seed", typeName: "int", public: false, writable: false, attributes: [],
    });
    assert.equal(fields[5].public, true);
    assert.equal(fields[5].writable, false);
    assert.equal(fields[5].defaultValue, 1);
    assert.throws(() => { fields[0].attributes[0].args[0] = -1; }, TypeError);
    assert.throws(() => { module.Spectrum[typeKey] = null; }, TypeError);

    // Exported nested classes have metadata even without an exported constructor.
    assert.equal(module.Album[typeKey].fields[1].typeName, "Detail");
    assert.equal(module.Detail[typeKey].fields[0].defaultValue, 2);
    assert.equal(module.Album().detail.weight, 2);
    for (let i = 0; i < 2; ++i) {
        const scope = vm.createScope();
        try {
            const bound = scope.bind(module);
            assert.notEqual(bound.Spectrum, module.Spectrum);
            assert.equal(bound.Spectrum[typeKey], snapshot.Spectrum);
            assert.equal(bound[typesKey], snapshot);
            assert.equal(bound.Spectrum().pitch, 25);
        } finally {
            scope.close();
        }
    }
    return snapshot;
}

function checkEntry(vm) {
    let snapshot;
    const source = file("reflection_entry");
    const module = vm.load(source, [], "main", info => { snapshot = info.entry; });
    assert.equal(module[entryKey], snapshot);
    checkFrozen(snapshot);
    assert.deepEqual(snapshot, {
        name: "main", returnTypeName: "void",
        parameters: [
            { name: "gain", typeName: "float", attributes: [] },
            { name: "left", typeName: "Samples", attributes: [
                { name: "Channel", args: ["left"], parameters: ["label"], attributes: [] },
            ] },
            { name: "right", typeName: "Samples", attributes: [] },
        ],
    });
    const { fields } = module.Samples[typeKey];
    assert.deepEqual(fields.map(f => [f.name, f.elementTypeName, f.elementCount]), [
        ["values", "float3", 4], ["indices", "uint", 8],
    ]);
    assert.equal(fields[0].typeName, module.Samples.values(module.Samples()).typeName);
    const scope = vm.createScope();
    try {
        const bound = scope.bind(module);
        assert.equal(bound[entryKey], snapshot);
        assert.throws(() => { bound[entryKey] = null; }, TypeError);
    } finally {
        scope.close();
    }
    // Selecting a second function in the same source keeps both declarations intact.
    const second = vm.load(source, [], "reset");
    assert.deepEqual(second[entryKey], { name: "reset", returnTypeName: "void", parameters: [] });
    assert.equal(module[entryKey], snapshot);
    return snapshot;
}

function checkLibrary(vm) {
    let snapshot;
    const library = vm.load(file("controls"), [], undefined, info => { snapshot = info; });
    assert.equal(snapshot.types.Controls, library.Controls[typeKey]);
    assert.equal(snapshot.entry, undefined);
    assert.equal(library[entryKey], undefined);
    assert.equal(library.Controls(10).offset, 11);
    assert.ok(snapshot.dependencies.some(p => path.basename(p) === "controls.slang"));
    assert.throws(() => vm.load(file("controls"), [], "", () => {}));
    assert.throws(() => vm.load(file("controls"), [], undefined, async () => {}), /synchronous/);
}

function checkImplicitEntries(vm) {
    let snapshot;
    const library = vm.load(file("reflection_library"), [__dirname], undefined, info => {
        snapshot = info.types;
    });
    assert.equal(snapshot.Options, library.Options[typeKey]);
    const options = library.Options(16);
    assert.equal(options.samples, 16);
    assert.equal(options.visible, true);
    assert.equal(library.identity(11), 11);
    assert.equal(library.helper, undefined);
}

function checkIdentity(vm) {
    // Same display name, different modules in one compiler session.
    const a = vm.load(file("identity_alpha"));
    const b = vm.load(file("identity_beta"));
    assert.equal(a.Sample[typeKey].name, b.Sample[typeKey].name);
    assert.notEqual(a.Sample[typeKey], b.Sample[typeKey]);
    assert.deepEqual(a.Sample[typeKey].fields.map(f => f.name), ["value"]);
    assert.deepEqual(b.Sample[typeKey].fields.map(f => f.name), ["value", "weight"]);
}

const vm = native.createVM();
let snapshot, entry;
try {
    snapshot = checkTypes(vm);
    entry = checkEntry(vm);
    checkLibrary(vm);
    checkImplicitEntries(vm);
    checkIdentity(vm);
} finally {
    vm.close();
}
global.gc?.();
assert.equal(entry.parameters[1].attributes[0].args[0], "left");
assert.equal(snapshot.Spectrum.fields[0].attributes[0].args[3], "pitch");
console.log("HGVM native type reflection tests passed.");
