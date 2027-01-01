// Call the selector directly to check which paths trigger or skip the suite
// and that only NUL bytes separate filenames, even when a name spans lines.
// Run with node .github/scripts/static-unit-test-filter.test.js.
"use strict";

const assert = require("node:assert/strict");
const { shouldRunStaticTests } = require("./static-unit-test-filter.js");

for (const path of [
  "source/slang/ast/slang-ast-type.h",
  "source/slang/semantic-checking/slang-check-decl.cpp",
  "source/slang/lower-to-ir/slang-lower-to-ir.cpp",
  "source/slang/ir/slang-ir.h",
  "source/slang/ir-passes/slang-ir-specialize.cpp",
  "source/slang/slang-compile-request.cpp",
  "source/slang/slang-compiler-tu.h",
  "source/slang/slang-emit.cpp",
  "tests/architecture/interface-specialization.slang.expected",
  "tools/slang-static-unit-test/unit-test-check-decl.cpp",
  "tools/unit-test/slang-unit-test.h",
  "CMakePresets.json",
  "cmake/SlangTarget.cmake",
  "tools/CMakeLists.txt",
  ".github/workflows/ci.yml",
  ".github/workflows/ci-slang-static.yml",
  ".github/workflows/nightly-slang-static.yml",
  ".github/actions/slang-static-test/action.yml",
  ".github/scripts/static-unit-test-filter.js",
]) {
  assert.equal(shouldRunStaticTests("README.md\0" + path + "\0"), true, path);
}

for (const path of [
  "tests/architecture/README.md",
  "tests/diagnostics/class-reference-initialization.slang",
  "tools/slang-unit-test/unit-test-api.cpp",
  "source/slang/ir-other/unrelated.cpp",
  "source/slang/emission/slang-emit-hlsl.cpp",
  "source/slang/slang-compiler-options.cpp",
  "source/core/slang-string.cpp",
]) {
  assert.equal(shouldRunStaticTests(path + "\0"), false, path);
}

// --no-renames lists both paths even when a file moves out of the selected tree.
assert.equal(shouldRunStaticTests("source/slang/ir/old.h\0other/new.h"), true);
assert.equal(shouldRunStaticTests(""), true);
// A newline inside one filename cannot introduce a second path.
assert.equal(
  shouldRunStaticTests("other/file\nsource/slang/ir/old.h\0"),
  false,
);
