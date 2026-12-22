// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const { setImmediate: nextTurn } = require("node:timers/promises");
const native = require(path.resolve(process.argv[2]));
assert.equal(native.memoryScopeVersion, 1);

const controlsFile = path.join(__dirname, "controls.slang");
const windowFile = path.join(__dirname, "window.slang");
const presentFile = path.join(__dirname, "present.slang");

function checkMemoryAccess(vm, library) {
    const scope = vm.createScope();
    try {
        assert.throws(() => vm.createScope());
        assert.throws(() => scope.bind({}));
        assert.throws(() => library.Controls(1));
        assert.throws(() => vm.close());
        const { Controls, Panel } = scope.bind(library);
        const c = Controls(3);
        const offset = Controls.offset(c);
        const panel = Panel(c);
        const child = panel.controls;
        assert.equal(c.offset, 4);
        assert.equal(Controls.twice(offset), 8);
        c.offset = 7;
        assert.equal(offset.value, 7);

        // A saved reference and the object's field share the same lock policy.
        scope.requireLock();
        function checkLockedOut() {
            assert.throws(() => c.offset);
            assert.throws(() => { c.offset = 10; });
            assert.throws(() => Controls.offset(c));
            assert.throws(() => offset.value);
            assert.throws(() => { offset.value = 10; });
            assert.throws(() => child.offset);
            assert.throws(() => panel.controls);
            assert.throws(() => Controls.twice(offset));
        }
        checkLockedOut();
        assert.equal(scope.obtainMemoryLock(() => {
            assert.equal(c.offset, 7);
            c.offset = 8;
            assert.equal(Controls.offset(child).value, 8);
            offset.value = 9;
            assert.throws(() => scope.obtainMemoryLock(() => {}));
            assert.throws(() => c.shifted(1));
            assert.throws(() => Controls(0));
            assert.throws(() => vm.load(controlsFile));
            assert.throws(() => scope.close());
            assert.throws(() => vm.close());
            return panel.controls.offset;
        }), 9);
        checkLockedOut();

        // Exceptions release the lock. Writes before an exception still apply.
        const failure = Error("stop editing");
        assert.throws(() => scope.obtainMemoryLock(() => {
            offset.value = 11;
            throw failure;
        }), e => e === failure);
        checkLockedOut();
        assert.throws(() => scope.obtainMemoryLock(async () => 12));
        assert.throws(() => scope.obtainMemoryLock(() => ({ then() {} })));
        checkLockedOut();
        assert.equal(scope.obtainMemoryLock(() => c.offset), 11);
    } finally {
        scope.close();
    }
}

function checkYields(vm, program, presentation, prints) {
    const scope = vm.createScope();
    try {
        const graph = scope.bind(program);
        const mixer = graph.Mixer();
        const gain = graph.Mixer.gain(mixer);
        let calls = 0;
        let coordinates = 0;
        // Even before requireLock(), event callbacks run inside a paused invocation.
        const window = vm.createWindow(32, 16, () => {
            assert.throws(() => mixer.frames);
            assert.throws(() => { gain.value = 100; });
            assert.throws(() => graph.Mixer.tint(mixer));
            assert.throws(() => scope.close());
            const open = scope.obtainMemoryLock(() => {
                assert.equal(mixer.frames, calls);
                assert.throws(() => mixer.scaled([1, 1, 1]));
                if (calls === 2) return false;
                gain.value = calls === 0 ? 2 : 5;
                mixer.tint = [calls, 1, 2];
                ++calls;
                return true;
            });
            assert.throws(() => gain.value);
            if (open && calls === 1) {
                // Reading an event array can call JS after onEvents returns.
                const move = [5, 0, 0, 0, 0, 0, 0];
                Object.defineProperty(move, "3", {
                    get() {
                        assert.throws(() => mixer.gain);
                        ++coordinates;
                        return 0;
                    },
                });
                return [move];
            }
            return open;
        }, () => assert.fail("No surface was created"));
        prints.scope = scope;
        assert.equal(graph.main(window, mixer), 7);
        assert.equal(prints.count, 2);
        assert.equal(calls, 2);
        assert.equal(coordinates, 1);
        assert.deepEqual(scope.obtainMemoryLock(() => mixer.gains), [2, 5]);
        assert.deepEqual(scope.obtainMemoryLock(() => mixer.tint), [1, 1, 2]);

        let presented = 0;
        const surface = vm.createWindow(32, 16, {
            onEvents: () => true,
            onPresent() {
                assert.throws(() => scope.obtainMemoryLock(() => {}));
                ++presented;
            },
        });
        scope.bind(presentation).main(surface, 1, -1);
        assert.equal(presented, 1);
    } finally {
        prints.scope = undefined;
        scope.close();
    }
}

function checkReuse(vm, library, program) {
    const first = vm.createScope();
    const { Controls, Panel } = first.bind(library);
    const old = Controls(1);
    const saved = old.shifted;
    const offset = Controls.offset(old);
    const getter = Object.getOwnPropertyDescriptor(old, "offset").get;
    const reference = Object.getOwnPropertyDescriptor(offset, "value");
    const child = Panel(old).controls;
    const stale = first.bind(program);
    const mixer = stale.Mixer();
    const window = vm.createWindow(32, 16, () => false, () => {});
    first.close();
    global.gc?.();

    const next = vm.createScope();
    try {
        const fresh = next.bind(library);
        const c = fresh.Controls(3);
        const freshOffset = fresh.Controls.offset(c);
        const graph = next.bind(program);
        const surface = vm.createWindow(32, 16, () => false, () => {});
        assert.throws(() => first.bind(library));
        assert.throws(() => first.obtainMemoryLock(() => {}));
        assert.throws(() => Controls(2));
        assert.throws(() => Controls.twice(2));
        assert.throws(() => saved(3));
        assert.throws(() => getter.call(old));
        assert.throws(() => getter.call(c));
        assert.throws(() => reference.get.call(freshOffset));
        assert.throws(() => reference.set.call(freshOffset, 5));
        assert.throws(() => Controls.offset(c));
        assert.throws(() => fresh.Controls.offset(old));
        assert.throws(() => fresh.Panel(old));
        assert.throws(() => fresh.Controls.twice(offset));
        assert.throws(() => stale.main(surface, graph.Mixer()));
        assert.throws(() => graph.main(window, graph.Mixer()));
        assert.throws(() => graph.main(surface, mixer));
        next.obtainMemoryLock(() => {
            assert.throws(() => child.offset);
            assert.throws(() => { old.offset = 9; });
            assert.throws(() => offset.value);
            assert.throws(() => { offset.value = 9; });
            assert.equal(c.offset, 4);
        });
        assert.equal(graph.main(surface, graph.Mixer()), 0);
        assert.equal(c.shifted(3), 7);
    } finally {
        next.close();
    }
}

async function checkCollectedWrappers(vm, library) {
    // Keep the extracted accessors alone. Once the original wrappers die, the
    // allocator can reuse a binding's address for a different field or run.
    const stale = [];
    function capture() {
        const scope = vm.createScope();
        try {
            const { Controls } = scope.bind(library);
            const controls = Controls(1);
            const offset = Controls.offset(controls);
            for (const { fields, ref } of stale) {
                for (const get of fields)
                    assert.throws(() => get.call(controls));
                assert.throws(() => ref.call(offset));
            }
            const fields = Object.values(Object.getOwnPropertyDescriptors(controls))
                .map(desc => desc.get).filter(Boolean);
            const ref = Object.getOwnPropertyDescriptor(offset, "value").get;
            stale.push({ fields, ref });
        } finally {
            scope.close();
        }
    }
    for (let i = 0; i < 16; ++i) {
        capture();
        global.gc?.();
        await nextTurn(); // Allow Node-API finalizers to run.
    }
}

function checkForeignVM(vm, library) {
    const foreign = native.createVM();
    try {
        const other = foreign.load(controlsFile);
        const obj = other.Controls(4);
        const scope = vm.createScope();
        try {
            const local = scope.bind(library);
            assert.throws(() => scope.bind(other));
            assert.throws(() => local.Controls.offset(obj));
            assert.throws(() => local.Controls.twice(other.Controls.offset(obj)));
            assert.throws(() => local.Panel(obj));
        } finally {
            scope.close();
        }
    } finally {
        foreign.close();
    }
}

async function main() {
    const prints = { count: 0 };
    const vm = native.createVM(line => {
        assert.equal(line, "tick");
        assert.throws(() => prints.scope.obtainMemoryLock(() => {}));
        ++prints.count;
    });
    try {
        const library = vm.load(controlsFile);
        const program = vm.load(windowFile, [__dirname]);
        const presentation = vm.load(presentFile, [], "main");
        checkMemoryAccess(vm, library);
        checkYields(vm, program, presentation, prints);
        checkReuse(vm, library, program);
        checkForeignVM(vm, library);
        await checkCollectedWrappers(vm, library);

        // Standalone code can still use the original module after the last scope.
        const c = library.Controls(5);
        c.offset = 12;
        assert.equal(library.Controls.twice(library.Controls.offset(c)), 24);
    } finally {
        vm.close();
    }
    console.log("HGVM native memory scope tests passed.");
}

main().catch(error => {
    console.error(error);
    process.exitCode = 1;
});
