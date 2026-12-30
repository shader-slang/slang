// Select PRs for static tests by matching changed paths against the compiler,
// test and build files that can affect the suite.
"use strict";

const directories = [
  "source/slang/ast/",
  "source/slang/semantic-checking/",
  "source/slang/lower-to-ir/",
  "source/slang/ir/",
  "source/slang/ir-passes/",
  "tools/slang-static-unit-test/",
  "tools/unit-test/",
  "tests/architecture/",
  ".github/actions/common-setup/",
  ".github/actions/submodule-update-retry/",
  ".github/actions/slang-static-test/",
];

const files = new Set([
  "CMakeLists.txt",
  "CMakePresets.json",
  "cmake/SlangTarget.cmake",
  "source/CMakeLists.txt",
  "source/slang/CMakeLists.txt",
  "tools/CMakeLists.txt",
  ".github/workflows/ci.yml",
  ".github/workflows/ci-slang-static.yml", // Previous name of the static workflow.
  ".github/workflows/nightly-slang-static.yml",
  ".github/scripts/static-unit-test-filter.js",
  ".github/scripts/static-unit-test-filter.test.js",
]);

// These entry points connect the front end, IR passes and code generation.
const driver =
  /^source\/slang\/slang-(check|compile-request|emit|compiler|compiler-tu|module)\.(cpp|h)$/;

// Return true if any NUL-delimited path from git diff --name-only -z matches
// the allowlist. Ignore Markdown even in listed directories. Run the tests
// on empty input because the diff gives us no basis for skipping them.
function shouldRunStaticTests(diff) {
  if (!diff) return true;
  return diff.split("\0").some((path) => {
    if (path.endsWith(".md")) return false;
    return (
      files.has(path) ||
      driver.test(path) ||
      directories.some((dir) => path.startsWith(dir))
    );
  });
}

if (require.main === module) {
  const diff = require("node:fs").readFileSync(0, "utf8");
  console.log("run-static=" + shouldRunStaticTests(diff));
}

module.exports = { shouldRunStaticTests };
