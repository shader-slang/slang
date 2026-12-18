"use strict";

const path = require("node:path");
const { createVM } = require(path.resolve(process.argv[2]));

// A slider can bind to any float field without keeping a separate copy of its value.
function slider(field) {
    return {
        get percent() { return field.value * 100; },
        set percent(value) { field.value = Math.min(100, Math.max(0, value)) / 100; },
    };
}

const vm = createVM();
try {
    const scene = vm.load(path.join(__dirname, "widget.slang"));
    const material = scene.Material(0.25);
    const metallic = slider(scene.Material.metallic(material));

    metallic.percent = 75;
    console.log("Vulkan result", scene.shade(material, 2)); // 1.5

    scene.fade(material);
    console.log("Updated slider", metallic.percent); // 37.5
} finally {
    vm.close();
}
